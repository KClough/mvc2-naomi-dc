#!/usr/bin/env python3
"""gen.py: moves.json (the game's own commands) + the names and assist types below -> movelist_data.inc (C tables) and check.txt.
Commands always come from the game code. Assist type words: John Malone's FAQ (2001/02), one source, compared with the code's assist moves and its select screen.
Works in the current folder."""
import json,re
D=json.load(open('moves.json'))
# short names per character: {command: name}; others keep the code's name without its remarks
N={
'01':{'uab':'Ultra Final Atomic Buster','screw':'Spinning Pile Driver','powerbomb':'Flying Powerbomb','catch':'Command Throw'},
'06':{'catch':'Optic Crush','neckbreaker':'Running Neckbreaker','rapid':'Rapid Punches','sweep':'Optic Sweep'},
'0a':{'leap':'Stolen Power Move'},'0b':{'cartwheel':'Cartwheel'},'0d':{'ucharge':'Gamma Charge (Up)'},
'15':{'daichi_catch':'Daichi no Kodomo (Catch)','daichi':'Daichi no Kodomo (Attack)'},
'1c':{'buster':'Charged Mega Buster','item_sel_tornado':'Item: Tornado Hold','item_sel_ball':'Item: Rock Ball','item_sel_shield':'Item: Leaf Shield','item':'Use the Item'},
'1d':{'item_sel_tornado':'Item: Tornado Hold','item_sel_ball':'Item: Rock Ball','item_sel_shield':'Item: Leaf Shield','item':'Use the Item'},
'1e':{'ashura':'Ashura Senkuu (Forward)','ashura_b':'Ashura Senkuu (Back)'},
'1f':{'cheer':'Cheer & Fire (Up)','cheer_k':'Cheer & Fire (Straight)','happy':'Smile & Missile (Low)','missile_j':'Hop & Missile','missile':'Smile & Missile'},
'22':{'ashura_f':'Ashura Senkuu (Forward)','ashura_b':'Ashura Senkuu (Back)','dark':'Change Form (Dark Sakura)','dshinkuu':'Shinkuu Hadouken'},
'23':{'otoko':'Otoko Michi','densetsu':'Chouhatsu Densetsu','zenten':'Rolling Taunt','kouten':'Back Roll Taunt'},
'25':{'teleport_0':'Teleport Forward (Short)','teleport_1':'Teleport Back (Short)','teleport_2':'Teleport Forward (Long)','teleport_3':'Teleport Back (Long)','catch':'Yoga Noogie'},
'27':{'zenpou':'Zenpou Tenshin (Roll)'},'28':{'explosion_f':'Cajun Explosion (Forward)','slash2':'Cajun Slash (Strong)'},
'2a':{},'2e':{'ccannon':'Shoulder Cannon (Low)'},
'2f':{'elem_p':'Toki-Rai (Lightning)','elem_k':'Toki-Hyo (Ice) / Toki-En (Fire)','dash':'Running Hyakuretsutou'},
'30':{'coil':'Carbonadium Coil','coil2':'Carbonadium Coil (Long)','jcoil':'Air Carbonadium Coil','jcoil2':'Air Carbonadium Coil (Long)','strike2':'Omega Strike (Long)','strike':'Omega Strike'},
'31':{'metamor':'Metamorphose','speed':'Speed Dance'},
'35':{'heart':'Armageddon','armageddon':'Heart of Darkness'},   # the code's remarks have the two swapped: shl35_00 rains down to the ground
'38':{'strike_pk':'Commando Strike: Hoover','strike':'Commando Strike: Sho / Genity'},
'3a':{'engo':'Engo Kougeki (Punch)','engo_k':'Engo Kougeki (Kick)'},
}
PK2=[('1e','ashura'),('1e','ashura_b'),('22','ashura_f'),('22','ashura_b')]      # ashura*_ck: both punches or both kicks
ZAN={'uab':1,'banish':1,'vodka':2,'blizzard':2}      # pl01_com_ck: 1 as himself only, 2 with Iron Body on only
NOTE={('12','com_field'):'hypers free for a time',('0a','com_leap'):'after Power Drain',('2f','com_dash'):'while it runs',('2a','extra'):'3 in a row',
      ('1c','com_item'):'item in hand',('1d','com_item'):'item in hand',('22','com_dark'):''}
# FAQ types alpha, beta, gamma; '?' after a type: the code's assist move does not plainly agree
T={'00':'Anti-Air Projectile Expansion','01':'Ground Throw Air-Throw','02':'Anti-Air Projectile Balance','03':'Anti-Air Projectile Balance','04':'Ground Throw Variety',
'05':'Ground Variety Projectile','06':'Projectile Anti-Air Expansion','07':'Expansion Anti-Air Dash','08':'Anti-Air Projectile Balance','09':'Projectile Variety Balance',
'0a':'Anti-Air Dash Throw','0b':'Projectile Anti-Air Dash','0c':'Capture Expansion Anti-Air','0d':'Ground Dash Anti-Air','0e':'Expansion Variety Launcher','0f':'Variety Anti-Air Projectile',
'10':'Throw Anti-Air Projectile','11':'Heal Dash Projectile','12':'Expansion Anti-Air Balance','13':'Anti-Air Capture Enhancement','14':'Heal Projectile Anti-Air','15':'Heal Enhancement Balance',
'16':'Projectile Anti-Air Expansion','17':'Projectile Anti-Air Variety','1b':'Projectile Anti-Air Expansion','1c':'Projectile Anti-Air Balance','1d':'Projectile Variety Balance',
'1e':'Projectile Anti-Air Expansion','1f':'Projectile Anti-Air Variety','20':'Expansion Ground Variety','21':'Projectile Anti-Air Balance','22':'Dash Projectile Expansion','23':'Projectile Anti-Air Variety',
'24':'Anti-Air Dash Expansion','25':'Projectile Ground Anti-Air','26':'Projectile Variety Expansion','27':'Anti-Air Projectile Expansion','28':'Projectile Expansion Launcher','29':'Ground Dash Variety',
'2a':'Projectile Expansion Variety','2b':'Expansion Projectile Launcher','2c':'Projectile Capture Launcher','2d':'Projectile Expansion Balance','2e':'Projectile Anti-Air Variety','2f':'Ground Projectile Launcher',
'30':'Throw Anti-Air Ground','31':'Projectile Variety Ground','32':'Dash Anti-Air Launcher','33':'Projectile Anti-Air Launcher','34':'Projectile Launcher Ground','35':'Ground Anti-Air Launcher',
'36':'Capture Dash Launcher','37':'Expansion Anti-Air Launcher','38':'Ground Anti-Air Expansion','39':'Ground Launcher Variety','3a':'Projectile Anti-Air Balance'}
# the assist moves the code only describes
A={'00':['Shoryuken','Hadouken','Tatsumaki Senpuukyaku'],'01':['','Flying Powerbomb',''],'0e':['','','Crouching Heavy Punch'],'10':['Throw','Kick','Gustaff Fire'],
'11':['Healing Herb','',''],'13':['','Spinning Chain','Mystic Orb (Strength)'],'14':['Healing Peach','',''],'15':['Green Fruit (Heal)','White Fruit (Defense)',''],
'1c':['Mega Buster','','Mega Buster'],'1f':['','Cheer & Fire (Up)',''],'28':['','','Crouching Heavy Punch'],'2a':['','Lightning Attack',''],'2b':['','','Crouching Heavy Punch'],
'2c':['','','Crouching Heavy Punch'],'2f':['','','Crouching Heavy Punch'],'30':['','','Burrowing Coil'],'31':['Dancing Swords','Dancing Swords','Standing Heavy Punch'],
'32':['','','Standing Heavy Kick'],'33':['','','Standing Heavy Kick'],'34':['','Standing Heavy Kick',''],'35':['','','Launcher'],'36':['','','Uppercut'],'37':['','','Standing Punch'],
'39':['Standing Heavy Punch','Standing Heavy Kick','Sliding Claw'],'3a':['Engo Kougeki (Punch)','Kobun Fire (High)','Kobun Fire (Low)'],'0d':['','','Gamma Charge (Up)']}
G={'01':['','',''],'0a':['','',''],'13':['','','Flammeile'],'14':["En'Ou","En'Ou",''],'2f':['Hyper Hyakuretsutou','',''],'31':['Stampede Sword','Stampede Sword','Hyper Metamorphose'],
'35':['Judgement Day','Heart of Darkness','Armageddon'],'3a':['Lunch Rush','Rushing King Kobun','Lunch Rush']}
def clean(s):
    s=re.sub(r'\s*\((?:[^()]*hyper[^()]*|in the air|air|assist|air, kick|also in the air|gamma assist)\)','',s)
    return re.sub(r'(,? in the air|, automatic|, dark form)$','',s).strip()
DG=dict(db='1',d='2',df='3',b='4',n='5',f='6',ub='7',u='8',uf='9')
def cmd(h,m):
    i=m['id'][4:]; b=m.get('btn') or ''
    B={'P':'L/H','K':'l/h','LP+HP':'L+H','LK+HK':'l+h','HP+LK':'H+l','LP':'L','HP':'H','LK':'l','HK':'h','START':'S','P/K':'L/H/l/h','':''}
    if (h,i) in PK2: b='L+H|l+h'
    else: b=B[b]
    if 'seq' in m:
        s=' '.join(DG.get(x) or B[x] for x in m['seq'])
        if h=='22': s+=' H'          # the FAQ's last button; the code's table ends before it (the two bytes after it in the program are heavy punch)
        return s
    if 'rot' in m: return '@ '+b
    if 'mash' in m: return '"tap fast "'+b
    if 'hold' in m: return '"hold, let go "'+b
    st=m.get('steps',[])
    if st==['any']: return '* '+b
    if 'charge' in m: return '"hold "'+DG[st[0]]+' '+DG[st[1]]+' '+b
    return (''.join(DG[x] for x in st)+' '+b).strip()
out=[];chk=[];maxw=0
for h,c in D.items():
    ms=[]
    for m in c['moves']:
        i=m['id'][4:] if m['id']!='extra' else 'extra'
        nm=N.get(h,{}).get(i) or clean(m['name'])
        form=0
        if h=='22':
            dark=i in('dmidare','dshinkuu','dshouou','djshouou','dhadou','djhadou','shungoku','ashura_f','ashura_b')
            both=i in('dark','haru','shunpu','jshunpu')
            form=0 if both else 2 if dark else 1
        if h=='01': form=ZAN.get(i,0)
        r=dict(n=nm,c=cmd(h,m),k=m['lv'] if m['kind']=='hyper' else 0,a=m['air'],f=form,t=NOTE.get((h,m['id']),''))
        for o in ms:                                        # the same move on the ground and in the air: one card
            if (o['n'],o['c'],o['k'],o['f'])==(r['n'],r['c'],r['k'],r['f']):
                if o['a']!=r['a']: o['a']='any'
                break
        else: ms.append(r)
    ms=[m for m in ms if not m['k']]+[m for m in ms if m['k']]
    a=[A.get(h,['']*3)[j] or clean(c['assist'][j][1]) for j in range(3)]
    g=[G.get(h,['']*3)[j] or clean(c['team'][j][1]) for j in range(3)]
    if h=='01': g=['His team hyper']*3
    if h=='0a': g=['Her team hyper']*3
    t=T[h].split()
    out.append((h,c['name'],ms,t,a,g))
q=lambda s:'"'+s.replace('\\','\\\\').replace('"','\\"')+'"'
with open('movelist_data.inc','w') as f:
    f.write('/* made by movelist/gen.py out of the game\'s own command tables: do not edit */\n')
    for h,n,ms,t,a,g in out:
        f.write('static const ML_MOVE ml_%s[] = {\n'%h)
        for m in ms: f.write('    { %s, %s, %s, %d, %d, %d },\n'%(q(m['n']),q(m['c']),q(m['t']),m['k'],dict(ground=0,any=1,air=2)[m['a']],m['f']))
        f.write('};\n')
    f.write('static const ML_CHAR ml_chars[] = {\n')
    for h,n,ms,t,a,g in out:
        f.write('    { 0x%s, %s, ml_%s, %d, { %s }, { %s }, { %s } },\n'%(h,q(n),h,len(ms),', '.join(map(q,t)),', '.join(map(q,a)),', '.join(map(q,g))))
    f.write('};\n')
with open('check.txt','w') as f:
    for h,n,ms,t,a,g in out:
        f.write(f'## {h} {n} ({len(ms)})\n')
        for m in ms: f.write('  %-34s %-26s %s %s %s\n'%(m['n'],m['c'],'H%d'%m['k'] if m['k'] else '',{'any':'AIR OK','air':'AIR','ground':''}[m['a']],('form%d '%m['f'] if m['f'] else '')+m['t']))
        for j in range(3): f.write('  %s %-12s %-28s + %s\n'%('abg'[j],t[j],a[j],g[j]))
print(sum(len(x[2]) for x in out),'cards; longest name',max((len(m['n']),m['n']) for x in out for m in x[2]),max((len(s),s) for x in out for s in x[4]+x[5]))
