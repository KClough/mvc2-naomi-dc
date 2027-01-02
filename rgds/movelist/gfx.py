#!/usr/bin/env python3
"""gfx.py SCRATCH SEL.BIN OUT: frame, cards, buttons, arrows, lettering and portraits -> movelist.bin (+ ids in movelist_gfx.inc).
Needs Google Chrome (or CHROME=its program), ImageMagick's magick, and the fonts Impact and Helvetica Neue.
movelist.bin holds portraits from your ROM and letters of your fonts: keep it to yourself."""
import subprocess,os,time,struct,json,re,sys,html
H=os.path.dirname(os.path.abspath(__file__)); T=sys.argv[1]; os.makedirs(T,exist_ok=True); O=sys.argv[3]
CH=os.environ.get('CHROME') or '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
def chrome(name,w,h,body,bg='00000000',dump=False):
    p=f'{T}/{name}.html'; open(p,'w').write(body)
    a=[CH,'--headless=new','--disable-gpu','--hide-scrollbars','--force-device-scale-factor=1',f'--user-data-dir={T}/prof-{name}',f'--window-size={w},{h}']
    out=f'{T}/{name}.'+('dom' if dump else 'png')
    if os.path.exists(out): os.remove(out)
    a+=['--dump-dom'] if dump else [f'--default-background-color={bg}',f'--screenshot={out}']
    q=subprocess.Popen(a+['file://'+p],stdout=open(out,'w') if dump else subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True)
    ok=lambda: os.path.exists(out) and ((b'</html>' in open(out,'rb').read()) if dump else open(out,'rb').read()[-8:-4]==b'IEND')
    t=time.time()
    while not ok() and q.poll() is None and time.time()-t<50: time.sleep(.2)
    try: os.killpg(q.pid,15)            # it does not end by itself here: only the one started above
    except ProcessLookupError: pass
    except PermissionError: q.terminate()
    q.wait(); assert ok(),name+' failed'
    if dump: return open(out).read()
def rgba(f,w,h): 
    b=subprocess.run(['magick',f'{T}/{f}.png','-crop',f'{w}x{h}+0+0','+repage','-depth','8','rgba:-'],capture_output=True).stdout
    assert len(b)==w*h*4,(f,len(b)); return b
# --- the frame: black, the select screen's name ribbon, the pills of its level counter
J=[];later=lambda *a,**k:J.append((a,k))
tick=''.join(f'<i style="left:{482+k*15}px;width:{11-k}px;opacity:{1-k*.12:.2f}"></i>' for k in range(8))
later('frame',1024,768,f'''<meta charset=utf8><style>*{{box-sizing:border-box;margin:0}}body{{width:1024px;height:768px;overflow:hidden;position:relative;background:#000}}
.rb{{position:absolute;left:0;top:26px;width:612px;height:76px;background:linear-gradient(#7a3cf0 0 5px,#5fe4ff 5px,#22a4f4 45%,#1668e0 calc(100% - 5px),#7a3cf0 calc(100% - 5px))}}
.rb i{{position:absolute;top:13px;height:50px;background:#d8ff5a}}
.ln{{position:absolute;left:0;right:0;height:3px;background:linear-gradient(90deg,#ffe81c,#ff9a7a 45%,#ff45e0)}}
.pl{{position:absolute;top:714px;height:44px;border-radius:22px;background:linear-gradient(#fff,#b9c8bd 50%,#8fa396 55%,#dfe8e0);border:2px solid #4b5a50;font:26px Impact;letter-spacing:1px;color:#e01028;display:flex;align-items:center;justify-content:center}}
.nr{{position:absolute;left:450px;top:714px;width:124px;height:44px;background:#101014;border:2px solid #8fa396;border-radius:6px}}</style>
<div class=rb>{tick}</div><div class=ln style="top:160px"></div>
<div class=pl style="left:20px;width:150px">&#9664;&nbsp;PREV</div><div class=nr></div><div class=pl style="right:20px;width:150px">NEXT&nbsp;&#9654;</div>''','000000ff')
# --- sprites
ARW=dict(u=(0,-1),d=(0,1),f=(1,0),b=(-1,0))
def arrow(k,c):
    if k==5: return f'<svg width=35 height=35 fill="{c}"><circle cx=17.5 cy=17.5 r=7 /></svg>'
    a={8:0,9:45,6:90,3:135,2:180,1:225,4:270,7:315}[k]
    return f'<svg width=35 height=35 fill="{c}"><path transform="rotate({a} 17.5 17.5)" d="M17.5 1.5L31 16.5H22.8V33H12.2V16.5H4Z"/></svg>'
S=[];E=[];x=y=0;rowh=0
def add(name,w,h,body):
    global x,y,rowh
    if x+w>1024: x=0;y+=rowh+2;rowh=0
    S.append((name,x,y,w,h)); E.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px">{body}</div>'); x+=w+2; rowh=max(rowh,h)
card=lambda a,b,c:f'<div style="width:485px;height:110px;border:3px solid {c};border-radius:6px;overflow:hidden;background:#0b0912"><div style="height:42px;background:linear-gradient({a},{b})"></div></div>'
add('CARD',485,110,card('#7b6cf0','#4a30b4','#6a5ae0')); add('CARD_H',485,110,card('#ff3fb4','#c00f6a','#ff3fb4'))
add('CARD_ON',485,110,'<div style="width:485px;height:110px;border:5px solid #d8ff5a;border-radius:6px"></div>')
add('ROW',376,66,'<div style="width:376px;height:66px;position:relative"><div style="position:absolute;left:0;top:0;width:310px;height:32px;background:linear-gradient(90deg,#3a1290,#7a2ee0);clip-path:polygon(0 0,100% 0,100% 100%,16px 100%)"></div><div style="position:absolute;left:16px;top:32px;width:294px;height:5px;background:linear-gradient(90deg,#ffe81c,#ff9a7a 45%,#ff45e0)"></div><div style="position:absolute;right:0;top:0;width:66px;height:66px;border:3px solid #35d8f4;background:#000"></div></div>')
add('FRAME',118,146,'<div style="width:118px;height:146px;border:5px solid #35d8f4;border-radius:3px"></div>')
add('FRAME_P',118,146,'<div style="width:118px;height:146px;border:5px solid #7a2ee0;border-radius:3px"></div>')
BT=[('Y','#ff5cc8'),('X','#35e08c'),('B','#3fb0ff'),('A','#ff4636'),('L1','#ffe030'),('R1','#ffe030'),('L2','#b48cff'),('R2','#b48cff'),('ST','#e8e8ee'),('SE','#e8e8ee'),('NO','#9098a8')]
TX=dict(ST='START',SE='SELECT',NO='?')
for z,fs,nm in((42,26,'B_'),(30,18,'S_')):
    for b,c in BT:
        t=TX.get(b,b); w=z if len(t)==1 else int(z*1.25) if len(t)==2 else int(z*(2.1 if b=='ST' else 2.4)); f=fs if len(t)<2 else int(fs*.82) if len(t)==2 else int(fs*.7)
        r=z//2 if len(t)<3 else 8
        add(nm+b,w,z,f'<div style="width:{w}px;height:{z}px;border-radius:{r}px;background:{c};border:2px solid #fff;display:flex;align-items:center;justify-content:center;font:900 {f}px Arial;color:#08060c">{t}</div>')
for c,nm in(('#fff','W'),('#ffe030','O')):
    for k in range(1,10): add(f'{nm}{k}',35,35,arrow(k,c))
add('TURN',42,42,'<svg width=42 height=42 fill=none stroke="#fff" stroke-width=5><path d="M21 5 A16 16 0 1 1 7.5 12.5"/><path d="M21 -3 L12 5 L21 13 Z" fill="#fff" stroke=none /></svg>')
add('ANY',42,42,'<svg width=42 height=42 fill="#fff"><path d="M21 0l7 9h-14zM21 42l7-9h-14zM0 21l9-7v14zM42 21l-9-7v14z"/><rect x=17 y=17 width=8 height=8 /></svg>')
SH=y+rowh+2
later('sprites',1024,SH,'<meta charset=utf8><style>*{box-sizing:border-box;margin:0}body{position:relative}svg{display:block}</style>'+''.join(E))
# --- lettering
OUT='color:#fff;-webkit-text-stroke:6px #0a1c5c;paint-order:stroke fill'
F=[('NAME',50,'50px Impact',2,OUT),('NAME2',36,'36px Impact',1,OUT.replace('6px','5px')),('NAME3',22,'22px Impact',1,'color:#fff'),
   ('LABEL',24,'24px Impact',2,'color:#19f08a'),('TITLE',25,'25px Impact',1,'color:#fff'),
   ('TAG',17,'17px Impact',1,'color:#ffee3a'),('WORD',20,'700 20px "Helvetica Neue"',0,'color:#fff'),('HINT',14,'700 14px "Helvetica Neue"',0,'color:#b9b4e8'),('PAGE',25,'25px Impact',1,'color:#fff')]
CHS=[chr(c) for c in range(32,127)]+['α','β','γ']
fonts=[];body=[];fy=0;js=[]
for n,s,css,ls,st in F:
    cw=int(s*1.55)+6; ch=int(s*1.55)+4; per=1024//cw; o=fy
    for i,c in enumerate(CHS):
        px,py=i%per*cw,fy+i//per*ch
        body.append(f'<div style=\'position:absolute;left:{px}px;top:{py}px;width:{cw}px;height:{ch}px;padding-left:{int(s*.25)}px;font:{css};line-height:{ch}px;white-space:pre\'><span style=\'display:inline-block;padding-right:{int(s*.3)}px;{st}\'>{html.escape(c)}</span></div>')
    fonts.append((n,o,cw,ch,per,int(s*.25))); fy+=(len(CHS)+per-1)//per*ch; js.append([css,ls])
later('fonts',1024,fy,'<meta charset=utf8><style>*{box-sizing:border-box;margin:0}body{position:relative}</style>'+''.join(body))
later('widths',400,300,'<meta charset=utf8><div id=o></div><script>const F='+json.dumps(js)+',C='+json.dumps(CHS)+';const x=document.createElement("canvas").getContext("2d");o.textContent="@@"+JSON.stringify(F.map(f=>{x.font=f[0];return C.map(c=>Math.round(x.measureText(c).width+f[1]))}))+"@@"</script>',dump=True)
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(4) as X: d=list(X.map(lambda j:chrome(*j[0],**j[1]),J))[3]
W=json.loads(re.search(r'@@(\[\[.*?\]\])@@',d)[1])
# --- portraits: the select screen's 64 x 256 strips
sys.path.insert(0,H); import array
from faces import P
sel=array.array('H'); sel.frombytes(open(sys.argv[2],'rb').read())
face=list(range(0x18))+[0x18]*3+list(range(0x19,0x19+37))
sp=bytearray()
for no in range(58):
    t=no>>2;ox=(no&3)*64
    strip=bytearray()
    for yy in range(24,104):
        for xx in range(64):
            v=sel[t*65536+(P[ox+xx]<<1|P[255-yy])]; strip+=bytes(((v>>11)*255//31,(v>>5&63)*255//63,(v&31)*255//31))
    sp+=strip
open(f'{T}/strips.rgb','wb').write(sp)
def sc(w,h,crop):
    return subprocess.run(['magick','-size',f'64x{80*58}','-depth','8',f'rgb:{T}/strips.rgb','-crop','64x80','+repage']+crop+['-filter','Lanczos','-resize',f'{w}x{h}!','-append','-depth','8','rgb:-'],capture_output=True).stdout
big=sc(108,136,[]); small=sc(60,60,['-crop','64x64+0+10','+repage'])
assert len(big)==108*136*3*58 and len(small)==60*60*3*58,(len(big),len(small))
fr=subprocess.run(['magick',f'{T}/frame.png','-depth','8','rgb:-'],capture_output=True).stdout; assert len(fr)==1024*768*3,len(fr)
sb=rgba('sprites',1024,SH); fb=rgba('fonts',1024,fy)
open(O+'/movelist.bin','wb').write(b'MVL1'+struct.pack('<6I',SH,fy,58,0,0,0)+fr+sb+fb+big+small)
with open(O+'/movelist_gfx.inc','w') as f:
    f.write('/* made by movelist/gfx.py: do not edit */\nenum { '+', '.join('SP_'+s[0] for s in S)+', SPRITES };\nstatic const short ml_sprite[SPRITES][4] = {\n'+''.join('    { %d, %d, %d, %d },\n'%s[1:] for s in S)+'};\n')
    f.write('enum { '+', '.join('FT_'+a[0] for a in fonts)+', FONTS };\nstatic const struct { short y, cw, ch, per, pad; unsigned char w[98]; } ml_font[FONTS] = {\n'+''.join('    { %d, %d, %d, %d, %d, { %s } },\n'%(a[1:]+(','.join(map(str,w)),)) for a,w in zip(fonts,W))+'};\n')
print('sprites',SH,'fonts',fy,'bytes',os.path.getsize(O+'/movelist.bin'))
