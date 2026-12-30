#!/usr/bin/env python3
"""Writes ug_data.h from guide.txt: the layout, the places of the letters in the unit's own guide pages, and the
letters those pages lack (Roboto Light, SIL Open Font License). The titles are drawn on the unit with the strokes of its
own font; here only their places are worked out. Holds no picture and no text of Teenage Engineering.
Usage: gen.py GLYPHS.json ROBOTO.ttf CONTENT, where CONTENT is the unit's folder `content`"""
import json,re,sys,os
import numpy as np
from PIL import Image,ImageDraw,ImageFont
H=os.path.dirname(os.path.abspath(__file__)); GL=json.load(open(sys.argv[1]))
MAP={'–':0x7f,'°':0x7e}; code=lambda c:MAP.get(c) or ord(c)
ADV={' ':5,'y':7,'u':8,'n':8,'h':8}
chars=[]; baked=[]                      # (code, tile, y, x, w, adv) or tile 255 with offset
used=set(); src=open(H+'/guide.txt',encoding='utf8').read()
R=ImageFont.truetype(sys.argv[2],15)
def bake(font,c,h,base,peak,gain):
    w=int(round(font.getlength(c))); b=font.getbbox(c,anchor='ls'); w=max(w,b[2])
    im=Image.new('L',(w,h)); ImageDraw.Draw(im).text((0,base),c,fill=255,font=font,anchor='ls')
    a=np.asarray(im).astype(int); a=np.clip(a*gain,0,255); return w,(a*peak/255).round().astype(int)
chap=[]
for l in src.split('\n'):
    if l.startswith('# '): t,p=[x.strip() for x in l[2:].split('|')]; chap.append([t,p.split(),[]])
    elif l.startswith('## '): t,p=[x.strip() for x in l[3:].split('|')]; chap[-1][2].append([t,p.split(),[]])
    else: chap[-1][2][-1][2].append(l.rstrip())
def adv(c): return ADV.get(c) or (GL[c][3] if c in GL else ex[c][0])
body=set(''.join(s[0]+''.join(s[2])+''.join(s[1]) for c in chap for s in c[2]))|set('0123456789')|set(''.join(p for c in chap for p in c[1]))
ex={c:bake(R,c,16,12,52,1.6) for c in body if c not in GL and c!=' '}
dot=np.zeros((16,4),int); dot[10:12,1:3]=50; dot[4:6,1:3]=50; ex[':']=(4,dot)
# A title is laid out as `USER GUIDE` is on the unit's first page: 0.75 of the font, its middle at 240.9, a gap of 3.5 plus the
# pair's kerning (5.5 without one), 11.4 for a space. In quarters of a pixel: the start (two bytes), then letter, step, ..., 0.
FONT=open(sys.argv[3]+'/display/op_font_34.svg').read(); KERN=json.load(open(sys.argv[3]+'/kerntable.json'))['kerntable']
def broad(c):
    i=FONT.index(' id="%s"'%(c if c.isalpha() else '_x3%s_'%c)); t=FONT[i:FONT.find(' id="',i+5)]; N=r'-?\d*\.?\d+'; xs=[]
    for m in re.findall(r'\spoints="([^"]*)"',t): xs+=[float(v) for v in re.findall(N,m)][::2]
    for m in re.findall(r'\sx[12]="([^"]*)"',t): xs.append(float(m))
    for m in re.findall(r'\sd="([^"]*)"',t):
        x=y=0; k=re.findall('[A-Za-z]|'+N,m); i=0
        while i<len(k):
            if k[i].isalpha(): o=k[i]; i+=1
            u=o.upper(); n={'M':2,'L':2,'H':1,'V':1,'C':6,'Z':0}[u]; v=[float(z) for z in k[i:i+n]]; i+=n; b=x if o.islower() else 0
            if u in 'MLC': x=b+v[-2]
            elif u=='H': x=b+v[0]
            xs.append(x)
    return (max(xs)-min(xs))*.75
def layout(t):
    t=t.lower(); at=0; pos=[]; last=None
    for i,c in enumerate(t):
        if c==' ': at+=11.4; last=None; continue
        if last: at+=3.5+.75*KERN[last+c] if last+c in KERN else 5.5
        pos.append((c,at)); at+=broad(c); last=c
    x=150.9-at/2; assert x>4,t
    q=[int(round((x+p)*4)) for _,p in pos]; o=[q[0]&255,q[0]>>8]
    for i,(c,_) in enumerate(pos): o+=[ord(c),q[i+1]-q[i] if i+1<len(q) else 1]
    assert max(o)<256; return o+[0]
W=218
def wrap(t):
    out=[];cur='';w=0
    for word in t.split(' '):
        ww=sum(adv(c) for c in word)
        if cur and w+5+ww>W: out.append(cur);cur=word;w=ww
        else: w+= (5 if cur else 0)+ww; cur=(cur+' '+word) if cur else word
        assert ww<=W,word
    return out+[cur]
COL={'blue':1,'ochre':2,'gray':3,'orange':4}
def enc(l):
    b=[]; 
    for part in re.split(r'\b(blue|ochre|gray|orange)\b',l):
        if part in COL: b+=[COL[part]]+[code(c) for c in part]+[5]
        else: b+=[code(c) for c in part]
    return b
PIC=[]
def pic(p):
    t=tuple(p); assert len(t)<=2,t
    if t not in PIC: PIC.append(t)
    return PIC.index(t)
def geom(p):                            # x0,w,y,h of the left picture
    if p==['op1']: return 10,221,72,80
    if p==['knobs']: return 58,120,50,120
    return (77,87,66,88) if len(p)==1 else (30,180,66,88)
tiles=[];ch=[];index=[];text=[];most=0
for ci,(title,p,secs) in enumerate(chap,1):
    first=len(tiles); off=0; k=0
    def add(kind,arg,sy0,sy1,x0,w,iy,h):
        global most
        nonlocal_[0]+=0
        index.append('%d,%d,%d,%d,%d,%d,%d'%(ci,sy0,sy1,x0,x0+w-1,iy,iy+h-1))
        tiles.append((kind,arg,w,h,nonlocal_[1])); nonlocal_[1]+=(w*h*2+31)&~31
    nonlocal_=[0,0]
    text_at=len(text); text+= layout(title)
    pc=pic(p); tiles_arg=(text_at,pc); add(0,text_at|(pc<<24),0,219,90,302,0,220)
    y=221
    for si,(head,pp,ls) in enumerate(secs):
        while ls and not ls[-1]: ls.pop()
        L=['%d. %s'%(si+1,head),'']
        for l in ls: L+=wrap(l) if l else ['']
        n=len(L); h=17+((56*(n+1)+2)//3); h=max(h,222 if si==len(secs)-1 else 200)
        at=len(text)
        for l in L: text+=enc(l)+[10]
        text[-1]=0
        gx,gw,gy,gh=geom(pp)
        add(1,pic(pp),y,y+h-1,gx,gw,y+gy,gh); add(2,at,y,y+h-1,240,231,y,h)
        y+=h+2
    ch.append((first,len(tiles)-first,nonlocal_[1])); most=max(most,nonlocal_[1])
    print(ci,title,'rows',y,'KB',nonlocal_[1]//1024,'tiles',len(tiles)-first)
idx='\n'.join(index)+'\n'
bits=[]; G=[]
def put(a):
    at=len(bits); f=a.flatten().tolist(); f+=[0]*(len(f)&1)
    bits.extend((min(15,f[i]//4))|(min(15,f[i+1]//4)<<4) for i in range(0,len(f),2)); return at
for c in sorted(body-{' '}):
    if c in GL: k,y,x,w=GL[c][:4]; G.append((code(c),k,y*512+x,w,adv(c)))
    else: w,a=ex[c]; G.append((code(c),255,put(a),w,w))
SPECIAL={'synth':0,'drum':1,'tape':2,'mixer':3}
def one(k):
    if k in SPECIAL: return SPECIAL[k],0
    if k=='op1': return 5,0
    if k=='knobs': return 6,0
    at=len(text); text.extend([code(c) for c in k]+[0]); return 4,at
pics=[]
for t in PIC:
    a=one(t[0]); b=one(t[1]) if len(t)>1 else (255,0); pics.append(a+b)
def arr(t,n,v): return 'static const %s %s[] = {%s};\n'%(t,n,','.join(map(str,v)))
o='// Written by gen.py from guide.txt. Do not edit.\n'
o+='enum { CHAPTERS = %d, SLOT_BYTES = %d, GLYPHS = %d, INDEX_BYTES = %d };\n'%(len(ch),most,len(G),len(idx))
o+=arr('u8','TEXT',text)+arr('u8','BITS',bits)
o+='static const Glyph GLYPH[] = {%s};\n'%','.join('{%d,%d,%d,%d,%d}'%g for g in G)
o+='static const Tile TILE[] = {%s};\n'%','.join('{%d,%du,%d,%d,%d}'%t for t in tiles)
o+='static const Chapter CHAPTER[] = {%s};\n'%','.join('{%d,%d}'%c[:2] for c in ch)
o+='static const Pic PIC[] = {%s};\n'%','.join('{%d,%d,%d,%d}'%p for p in pics)
o+='static const char INDEX[] =\n'+'\n'.join('"%s\\n"'%l for l in index)+';\n'
open(H+'/ug_data.h','w').write(o); print('slot',most,'text',len(text),'bits',len(bits),'index',len(idx),'baked',''.join(sorted(ex)))

r=json.load(open(H+'/recipe.json')); r['card']['asks'][0]['bytes']=3*most+222000; json.dump(r,open(H+'/recipe.json','w'),indent=1)
