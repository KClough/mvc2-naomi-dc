#!/usr/bin/env python3
"""extract.py: the command list of all 56 characters out of the game's own code (src/s_plXX.c) -> moves.json in the current folder
Only commands that plXX_com_ck really checks are taken. Names: the source's comments, with NAMES below for spelling.
Irregular moves (no command table, or one that only works in some state) are written by hand in EXTRA/NOTE/SKIP,
each from the check routine named beside it."""
import re, json, os
S=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../')
KEY=dict(KEY_START=0x8000,KEY_UP=0x2000,KEY_DOWN=0x1000,KEY_FORWARD=0x800,KEY_BACK=0x400,KEY_LP=0x200,KEY_HP=0x100,KEY_LK=0x40,KEY_HK=0x20,KEY_PUNCH=0x300,KEY_KICK=0x60,KEY_ATCK=0x360)
COM=dict(COM_ATCK_NG=0x20,COM_SW_NOW=0x40,COM_NO_SW=0x80,COM_HYPER=0x100,COM_CUT=0x800,COM_GROUND=0x1000,COM_AIR=0x2000,COM_FREE=0x4000,COM_ALL_SW=0x8000)
DIR={0x1000:'d',0x1800:'df',0x800:'f',0x1400:'db',0x400:'b',0x2000:'u',0x2800:'uf',0x2400:'ub',0:'n'}
NAME={0:'Ryu',1:'Zangief',2:'Guile',3:'Morrigan',4:'Anakaris',5:'Strider Hiryu',6:'Cyclops',7:'Wolverine',8:'Psylocke',9:'Iceman',0xa:'Rogue',0xb:'Captain America',0xc:'Spider-Man',0xd:'Hulk',0xe:'Venom',0xf:'Dr. Doom',0x10:'Tron Bonne',0x11:'Jill',0x12:'Hayato',0x13:'Ruby Heart',0x14:'SonSon',0x15:'Amingo',0x16:'Marrow',0x17:'Cable',0x1b:'Chun-Li',0x1c:'Mega Man',0x1d:'Roll',0x1e:'Akuma',0x1f:'B.B. Hood',0x20:'Felicia',0x21:'Charlie',0x22:'Sakura',0x23:'Dan',0x24:'Cammy',0x25:'Dhalsim',0x26:'M. Bison',0x27:'Ken',0x28:'Gambit',0x29:'Juggernaut',0x2a:'Storm',0x2b:'Sabretooth',0x2c:'Magneto',0x2d:'Shuma-Gorath',0x2e:'War Machine',0x2f:'Silver Samurai',0x30:'Omega Red',0x31:'Spiral',0x32:'Colossus',0x33:'Iron Man',0x34:'Sentinel',0x35:'Blackheart',0x36:'Thanos',0x37:'Jin',0x38:'Captain Commando',0x39:'Wolverine (Bone)',0x3a:'Servbot'}
SKIP={(0x11,'com_cerberus'):0,(0x2f,'com_bushin'):0}; SKIP.clear()
# note under the move, from its check routine
NOTE={(0x0a,'com_leap'):'After Power Drain on Ken, Wolverine, Cammy',(0x2f,'com_dash'):'During Hyakuretsutou',(0x04,'com_coffin'):'',
 (0x22,'com_dark'):'Changes to and from Dark Sakura',(0x23,'com_zenten'):'Taunt',(0x23,'com_kouten'):'Taunt',(0x1c,'com_item'):'After picking up a power-up',(0x12,'com_field'):'Then hypers cost nothing for a time'}
# moves with no command table: (name, kind, air, steps, buttons, note); from the routine in the comment
EXTRA={1:[('Double Lariat','special','any',[],'LP+HP',''),('Quick Double Lariat','special','any',[],'LK+HK','')],  # lariat_ck, qlariat_ck
 7:[('Drill Claw','special','any',['any'],'HP+LK','')],0x39:[('Drill Claw','special','any',['any'],'HP+LK','')],       # drill_ck
 0x2a:[('Lightning Attack','special','any',['any'],'HP+LK','Up to three in a row')],                                    # lattack_ck
 0x33:[('Smart Bomb','special','any',[],'HP+LK','')],0x2e:[('Smart Bomb','special','any',[],'HP+LK','')]}               # bomb_ck
def val(t,T):
    v=0
    for x in t.split('|'):
        x=x.strip(); v|=T[x] if x in T else int(x,0)
    return v
def btn(v,allsw):
    if v==0x300: return 'LP+HP' if allsw else 'P'
    if v==0x60: return 'LK+HK' if allsw else 'K'
    if v==0x360: return 'P/K'
    n=[k for k,b in (('LP',0x200),('HP',0x100),('LK',0x40),('HK',0x20),('START',0x8000)) if v&b]
    return '+'.join(n)
out={}
for c in NAME:
    h='%02x'%c; s=open(S+f'src/s_pl{h}.c',encoding='latin1').read(); d=open(S+f'include/pl{h}_def.h',encoding='latin1').read()
    sp={m[0]:m[1].strip() for m in re.findall(r'#define\s+(pl.._sp_\w+)\s+\w+(?:\s*/\*(.*?)\*/)?',d)}
    fn={m[1]:m[2] for m in re.finditer(r'\n(?:static )?(?:Uint8|int|void)\s+(\w+)\( PLAYER_WORK \*pl_w \)\n\{(.*?)\n\}',s,re.S)}
    tab={}
    for m in re.finditer(r'Uint16 (com_\w+)\[\] = \{(.*?)\} ;(?:\s*/\*(.*?)\*/)?',s): tab[m[1]]=([x.strip() for x in m[2].split(',')],(m[3] or '').strip())
    mv=[];seen=set()
    for f in re.findall(r'(\w+)\( pl_w \)',fn[f'pl{h}_com_ck']):
        if f not in fn or f in ('snapback_ck','chouhatsu_ck'): continue
        b=fn[f]; lv3='gauge_level < 3' in b
        rd=re.search(r'com_(nml|seq|tame|rot|renda|hold)_ck',b)
        for t in re.findall(r'\bcom_\w+',b):
            if t not in tab or t in seen: continue
            seen.add(t); w,cm=tab[t]; kind=rd[1]; fl=val(w[1],COM) if kind!='renda' else 0; r=w[4:]
            m=dict(id=t,name=cm,kind='hyper' if fl&0x100 else 'special',lv=3 if lv3 else (1 if fl&0x100 else 0),air='air' if fl&0x2000 else 'ground' if fl&0x1000 else 'any',ck=f)
            n=int(w[0])
            if kind=='nml': m['steps']=[DIR[val(x,KEY)] for x in r[:n]]; m['btn']='' if fl&0x80 else btn(val(r[n],KEY),fl&0x8000)
            elif kind=='seq': m['seq']=[DIR.get(val(x,KEY)) if val(x,KEY) in DIR else btn(val(x,KEY),0) for x in r]
            elif kind=='tame': m['charge']=n; m['steps']=[DIR[val(x,KEY)] for x in r[:2]]; m['btn']=btn(val(r[2],KEY),fl&0x8000)
            elif kind=='rot': m['rot']=n; m['btn']=btn(val(r[0],KEY),fl&0x8000)
            elif kind=='renda': m['mash']=n; m['btn']=btn(val(r[0],KEY),0)
            elif kind=='hold': m['hold']=n; m['btn']=btn(val(r[0],KEY),0)
            if NOTE.get((c,t)): m['note']=NOTE[c,t]
            mv.append(m)
    for e in EXTRA.get(c,[]): mv.append(dict(id='extra',name=e[0],kind=e[1],lv=0,air=e[2],steps=e[3],btn=e[4],ck='by hand',**({'note':e[5]} if e[5] else {})))
    def team(f):
        b=fn[f'pl{h}_sp_{f}']; r=[None]*3
        t=re.search(r'static Uint8 (\w+)\[.*?= \{(.*?)\n?\s*\} ;',b,re.S)
        if t: x=re.findall(r'pl.._sp_\w+',t[2]); return x[:3]
        cs=[]
        for l in b.split('\n'):
            m=re.match(r'\s*case (\d)',l)
            if m: cs.append(int(m[1]))
            m=re.search(r'pl_sp_type = (pl.._sp_\w+)',l)
            if m:
                for k in cs or [0,1,2]: r[k]=m[1]
            if 'break' in l: cs=[]
        return r
    A,G=team('assist'),team('gattai')
    out[h]=dict(id=c,name=NAME[c],moves=mv,assist=[[x,sp.get(x,'')] for x in A],team=[[x,sp.get(x,'')] for x in G],unused=sorted(set(tab)-seen))
json.dump(out,open('moves.json','w'),indent=1)
print(len(out),'characters',sum(len(v['moves']) for v in out.values()),'moves')
for h,v in out.items():
    bad=[x for x in v['assist']+v['team'] if not x[0] or not x[1]]
    if bad or v['unused']: print(h,v['name'],'no text:',[x[0] for x in bad],'unused:',v['unused'])
