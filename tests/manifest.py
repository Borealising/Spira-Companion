"""Check the touch map and the archive without game data or a running host."""
from hashlib import sha256
from pathlib import Path
import json
import re
import struct
import zipfile

def check_manifest(meta, panel, groups):
    assert meta['title_id'] == panel['title_id'] == '0100BC300CB48000'
    assert meta['min_runtime'] == panel['min_runtime'] == 25
    assert meta['module'] == panel['module'] and panel['requires_module']
    assert meta['module']['build_ids'] == ['1CE9F39DDB8A1A93D95309C346E66D9D00000000000000000000000000000000']
    assert panel['canvas_w'] == 1240 and panel['canvas_h'] == 1080
    persisted = panel['persist_flags']
    flags = [k for k in persisted if not k.startswith(('spira.atlas.','spira.goal.')) and k!='spira.reduce_motion']
    memory = {f'spira.atlas.{t}.{w}' for t in (1,2) for w in range(10)}
    memory.update({'spira.goal.1','spira.goal.2'})
    assert len(persisted)==len(set(persisted))==251+len(memory)
    assert set(persisted)==set(flags)|memory|{'spira.reduce_motion'}
    assert panel['enforce_gate']=={'point': 'spira.flush', 'max': 1}
    scheduled = {rule['action'] for rule in panel['enforce']}
    buttons=('DUp','DDown','DLeft','DRight','A','B','X','Y')
    pad_actions={op+b for op in ('arm.','press.') for b in buttons}
    assert scheduled=={'save.'+k for k in memory}|{'remember.focus','remember.dirty'}|pad_actions
    assert panel['actions']['remember.focus']=={'kind':'set_value','flag':'spira.pad','value':'$spira.focus'}
    assert panel['actions']['remember.dirty']=={'kind':'set_value','flag':'spira.dirty','value':'$spira.atlas.sync'}
    for key in memory:
        assert panel['actions']['save.'+key]=={'kind':'set_value','flag':key,'value':'$'+key}
    assert len(set(flags)) == len(flags) == 250
    assert set(persisted)|{'spira.pad','spira.dirty'}|{'spira.arm.'+b for b in buttons} == set(panel['flags'])
    assert not any(panel['flags'].values())
    # Runtime 25 checks flags in rule order. A pulse must execute exactly
    # one action, without even invoking its seven siblings as refusals.
    derived={d['name']:d['expr'] for d in panel['derived']}
    assert derived['spira.deliver']=='spira.pulse && (@flag:spira.pad != 3 || @nav.active)'
    assert derived['spira.flush']=='spira.atlas.sync || spira.focus != @flag:spira.pad || spira.deliver'
    for i,b in enumerate(buttons,8):
        gate='spira.press.'+b
        assert derived[gate]==f'spira.deliver && spira.pulse == {i}'
        assert panel['actions']['arm.'+b]=={'kind':'set_value','flag':'spira.arm.'+b,'value':'$'+gate}
        assert panel['actions']['press.'+b]=={'kind':'button','button':b,'frames':4,'enabled_bind':gate}
    state=panel['flags'].copy()
    for pulse in (*range(8,16),0,14,8,8,0):
        for dirty in (1,0):
            values={'spira.atlas.sync':dirty,'spira.focus':3,**dict.fromkeys(memory,0)}
            values.update({'spira.press.'+b:int(i==pulse) for i,b in enumerate(buttons,8)})
            calls=[]
            written=set()
            for rule in panel['enforce']:
                assert rule['every_ms']==1
                if 'flag' in rule and not state[rule['flag']]:
                    continue
                op=panel['actions'][rule['action']]
                if op['kind']=='button':
                    assert values[op['enabled_bind']]
                    calls.append(op['button'])
                else:
                    state[op['flag']]=values[op['value'][1:]]
                    written.add(op['flag'])
            assert calls==([buttons[pulse-8]] if pulse else [])
            assert written&set(persisted)==(memory if dirty else set())
    assert all(re.fullmatch(r'spira\.[12]\.[0-7]\.[0-5][0-9]', k) for k in flags)
    assert len(panel['pages']) == 1
    prefetch, image, *widgets = panel['pages'][0]['widgets']
    widgets,feedback=widgets[:-8],widgets[-8:]
    for i,overlay in enumerate(feedback,8):
        key=next(w for w in widgets if w['on_tap']==f'kit.{i}')
        x,y,w,h=key['rect']
        assert overlay=={'type':'rect','rect':[x+4,y+4,w-8,h-8],'color':'#40FFBE52',
                         'hide_bind':'spira.held','keep_min':i,'keep_max':i}
    assert prefetch=={'type':'image','rect':[0,0,1,1],'src_hold':False,
                      'src_bind':'spira.next','need_bind':'spira.prefetch'}
    assert image['rect']==[0,0,1240,1080]
    assert image['src_bind'] == 'spira.frame' and image['src_hold']
    for w in widgets:
        x,y,width,height = w['rect']
        assert 0 <= x < x+width <= 1240 and 0 <= y < y+height <= 1080
        if w['on_tap'].startswith('browse.'):
            # Focus indicators sit on top of the full-size launch target.
            assert w['need_bind']=='spira.launcher' and y>=1052 and width>=160
            assert height==2*panel['nav']['frame']
        elif w['on_tap'].startswith('outfit.') and y==419:
            assert width>=135 and height==56
        else:
            assert min(width,height) >= 72, w
        action = panel['actions'][w['on_tap']]
        assert action['kind'] in ('flag','module','view_zoom_step','view_reset')
        assert w['on_tap'] not in scheduled
        if action['kind'].startswith('view_'):
            assert action['view']=='spira-chart' and w['need_bind']=='spira.local'
    assert {w['on_tap'] for w in widgets} | scheduled == set(panel['actions'])

    def at(x,y,status):
        def match(w):
            left,top,width,height=w['rect']
            return (left<=x<left+width and top<=y<top+height and
                    ('need_bind' not in w or status.get(w['need_bind'])) and
                    ('hide_bind' not in w or
                     w['keep_min']<=status.get(w['hide_bind'],0)<=w['keep_max']))
        hits=[panel['actions'][w['on_tap']] for w in widgets if match(w)]
        if len(hits)==2 and hits[0].get('action')=='launch':
            return hits[-1]  # underlines above the shared gesture target
        assert len(hits)<=1, (x,y,hits)
        return hits[0] if hits else {}

    # A corner-only overlap is enough for one input to match two buttons.
    # Intersect the complete active rectangles for each independent menu.
    def disjoint(*bindings, **values):
        state={'spira.'+key:1 for key in bindings}
        if 'launcher' not in bindings:
            state['spira.navigation']=1
        state.update({'spira.'+key:value for key,value in values.items()})
        active=[]
        for widget in widgets:
            if widget.get('id')=='spira-launch':continue
            if 'need_bind' in widget and not state.get(widget['need_bind']): continue
            if 'hide_bind' in widget and not (
                widget['keep_min']<=state.get(widget['hide_bind'],0)<=widget['keep_max']): continue
            x,y,w,h=widget['rect']
            for other in active:
                a,b,r,t=other['rect']
                assert x+w<=a or a+r<=x or y+h<=b or b+t<=y, (widget,other)
            active.append(widget)

    disjoint('loadout','fight','currentfight','paged','older','newer')
    disjoint('map','picture','step','service','floor','here','memory','local')
    assert at(992,881,{'spira.service':1})==dict(kind='module',action='chart',argument=9)
    for direction,x,bind in ((1,600,'older'),(-1,910,'newer')):
        assert at(x,294,{'spira.'+bind:1})==dict(kind='module',action='recall',argument=direction)
    disjoint('loadout','paged',gearrows=6)
    disjoint('map','picture','step','open','floor','here','memory','local')
    disjoint('confirm')
    for count in range(4):
        disjoint('history','earlier','later','newlines',bookrows=count)
    disjoint('overview','switch_game')
    assert at(912,201,{'spira.overview':1})==dict(kind='module',action='fiends',argument=0)
    for page in (1,2,3,4):
        disjoint('switch_game','hunt_here','hunt_next',fiends=page)
        status={'spira.fiends':page}
        def collection(x,y,n):
            assert at(x,y,status)==dict(kind='module',action='fiends',argument=n)
        collection(108,201,1)
        if page<=2:
            assert not at(493,889,status) and not at(887,889,status)
            status.update({'spira.hunt_here':1,'spira.hunt_next':1})
            for x,y,n in ((1075,201,2),(164,889,5),(493,889,6),(887,889,7)):
                collection(x,y,n)
        else:
            collection(444,201,3)
            collection(735,201,4)
        if page==1:
            for i in range(13):
                collection(250+582*(i//7),296+84*(i%7),10+i)
            assert at(859,799,status)=={}
        else:
            assert at(246,296,status)=={}
            if page==2:
                collection(342,201,8)
                collection(899,201,9)
            if page==3:
                assert at(1084,201,status)=={}
            if page==4:
                collection(1084,201,2)
    for count in range(1,5):
        disjoint('paged',members=count)
    disjoint('profile','paged',members=4)
    disjoint('profile','paged','statusitems','statusgear',members=4)
    for i,(x,y) in enumerate(((250,782),(831,782),(602,340))):
        assert at(x,y,{'spira.statusgear':1,'spira.statusitems':1})==dict(
            kind='module',action='from_status',argument=i)
        assert not at(x,y,{'spira.profile':1})
    disjoint('profile','paged','modes',members=4)
    for i in range(3):
        hit=at(395+188*i,202,{'spira.profile':1})
        assert hit==dict(kind='module',action='profile',argument=i)
        assert not at(395+188*i,202,{'spira.members':4})
    for x,direction in ((163,-1),(1050,1)):
        assert at(x,890,{'spira.modes':1})==dict(kind='module',action='modes',argument=direction)
        assert not at(x,890,{'spira.profile':1})
    disjoint('hub','guidehome','switch_game')
    disjoint('overview','switch_game')
    disjoint('guide','back','paged','switch_game')
    for n in range(4):
        disjoint('hub','guidehome','sequel',allies=n+1)
        for row in range(3):
            assert at(610,333+186*row,{'spira.allies':n+1})['argument']==min(row,n)+1
    for n,(x,y) in enumerate(((610,201),(600,340),(900,530),(1130,730),(190,300),(290,445),(140,610),(315,730))):
        for game in (0,1):
            assert at(x,y,{'spira.hub':1,'spira.allies':4,'spira.sequel':game})==dict(kind='module',action='hub',argument=n)
    disjoint('waiting')
    disjoint('launcher')
    disjoint('overview')
    disjoint('guide','paged','back',*('note.'+str(i) for i in range(6)),
             **{'row.'+str(i):10000+i for i in range(6)})

    launcher={'spira.launcher':1}
    order=panel['pages'][0]['nav_order']
    assert len(set(order))==len(order)==len(widgets)-1 and 'spira-launch' not in order
    assert panel['nav']['enabled'] and panel['nav']['toggle']=='Minus+ZR'
    assert order[:2]==[w['id'] for w in widgets[1:3]]==['launch-x','launch-x2']
    by_id={w['id']:w for w in widgets}
    assert [by_id[k]['on_tap'] for k in order[2:8]]==['tab.'+str(i) for i in (5,0,1,2,3,4)]
    assert [k for k in order if by_id[k].get('need_bind')=='spira.launcher']==order[:2]
    launch_hit=dict(kind='module',action='launch',argument='$payload')
    assert all(at(x,y,launcher)==launch_hit for x,y in ((0,0),(1100,61),(790,125),(420,1020),(627,950),(1239,1079)))
    assert at(680,200,{'spira.history':1})['argument']==3
    for count in range(4):
        for row in range(3):
            hit=at(1140,329+(206 if count==2 else 152)*row,{'spira.bookrows':count})
            assert hit==(dict(kind='module',action='history',argument=4+row) if row<count else {})
    navigation={'spira.navigation':1}
    for game in range(2):
        assert at(180+600*game,994,launcher)==launch_hit
        l,t,w,h=by_id[order[game]]['rect']
        assert (l+w<=530-86 if game==0 else l>=710+86-1052//6)
        assert at(l+w//2,t+h//2,launcher)==dict(kind='module',action='browse',argument=game)
        assert not at(620,554+178*game,navigation)
        assert at(961+164*game,78,launcher)==launch_hit
        # Unused header pixels must not consume a tap after either launch.
        for x in (879+164*game,961+164*game,1042+164*game):
            assert not at(x,78,navigation)
            assert at(x,78,{**navigation,'spira.switch_game':1})==dict(
                kind='module',action='game',argument=game)
    for i,tab in enumerate((5,0,1,2,3,4)):
        x=1240*i//6+100
        assert at(x,1020,launcher)['action'] in ('launch','browse')
        hit=at(x,1020,navigation)
        assert (hit['action'],hit['argument'])==('tab',tab)
    assert at(680,887,{'spira.history':1}) == {}
    assert at(240,890,{'spira.earlier':1})['argument']==-1
    assert at(607,890,{'spira.newlines':1})['argument']==1
    assert at(1050,890,{'spira.later':1})['argument']==0
    for i in range(8):
        assert at(201,300+86*i,{'spira.overview':1})==dict(kind='module',action='group',argument=i)
    for i in range(3):
        hit=at(171+262*i,201,{'spira.loadout':1,'spira.paged':1})
        assert hit==dict(kind='module',action='loadout',argument=i)
    for i in range(2):
        assert at(187+240*i,294,{'spira.fight':1,'spira.currentfight':1})['argument']==i
        assert at(201+586*i,801,{'spira.waiting':1})['action']=='shortcut'
    for nr in range(7):
        for i in range(6):
            hit=at(90,305+89*i,{'spira.gearrows':nr})
            assert hit==(dict(kind='module',action='gear_row',argument=i) if i<nr else {})
    # Every live equipment control has its own centre and navigation stop.
    def outfit(x,y,state):
        hit=at(x,y,state)
        assert hit==dict(kind='module',action='outfit',argument=((x-43)<<32)|(y-253))
    for count in range(1,11):
        state={'spira.outfit':1,'spira.faces':count,'spira.compare':1,'spira.pieces':4}
        disjoint('loadout','outfit','paged','compare','kit.0',faces=count,pieces=4)
        for i in range(count):
            outfit(43+(1154*i//count+1154*(i+1)//count)//2,331,state)
        for i in range(2):
            outfit(294,540+130*i,state)
        for x in (716,944,1104):
            outfit(x,447,state)
        for rows in range(5):
            state['spira.pieces']=rows
            for i in range(4):
                y=515+81*i
                if i<rows:
                    outfit(876,y,state)
                else:
                    assert not at(876,y,state)
    disjoint('loadout','comparing','alternatives','kit.0')
    for x in (178,937,1137):
        outfit(x,300,{'spira.comparing':1,'spira.alternatives':1})
    disjoint('loadout','paged','kit.0',gearrows=6)
    for ids in (range(1,8),[2,*range(8,16)]):
        disjoint(*(f'kit.{i}' for i in ids))
        state={f'spira.kit.{i}':1 for i in ids}
        stops=[by_id[k] for k in order if state.get(by_id[k].get('need_bind'))]
        assert stops[0]['on_tap']=='kit.2' and len(stops)==len(ids)
        for stop in stops:
            x,y,w,h=stop['rect']
            i=int(stop['on_tap'].split('.')[1])
            assert at(x+w//2,y+h//2,state)==dict(kind='module',action='kit',argument=i)
    assert at(1054,873,{'spira.kit.0':1})==dict(kind='module',action='kit',argument=0)
    assert at(1054,873,{'spira.kit.1':1,'spira.kit.2':1})==dict(kind='module',action='kit',argument=2)
    chart=next(w for w in widgets if w.get('id')=='spira-chart')
    assert chart['type']=='image' and chart['src_bind']==image['src_bind']
    assert chart['src_hold'] and chart['need_bind']=='spira.picture'
    assert chart['pan_zoom'] and chart['min_zoom']==1 and chart['max_zoom']==4
    assert chart['pan_bounds']==[0,0,1,1] and chart['payload']=='$tap'
    assert chart['rect']==[44,258,1152,564]
    assert chart['view_reset_bind']=='spira.reset'
    # Image widgets read src_rect as float[4] and truncate pixel dimensions.
    def f32(v):
        return struct.unpack('f',struct.pack('f',v))[0]
    u,v,r,b=map(f32,chart['src_rect'])
    assert [int(f32(u*1240)),int(f32(v*1080)),
            int(f32(f32(r-u)*1240)),int(f32(f32(b-v)*1080))]==chart['rect']
    status={'spira.'+k:1 for k in ('map','picture','local','here','memory','step','open')}
    assert at(600,600,status)==dict(kind='module',action='pin',argument='$payload')
    status['spira.floor']=1
    for i,x in ((0,116),(1,264),(8,410),(2,548),(3,714)):
        assert at(x,198,status)==dict(kind='module',action='chart',argument=i)
    for n,x in enumerate((90,1151)):
        assert at(x,903,status)['argument']==4+n
        assert at(422+n*401,660,{'spira.confirm':1})['argument']==6+n
    assert at(918,876,status)['argument']==1
    assert at(879,193,status)['factor']==2/3 and at(1138,193,status)['factor']==1.5
    assert at(1000,199,status)['kind']=='view_reset'
    assert at(620,620,{})=={} and at(879,193,{'spira.map':1})=={}
    used=set()
    for game,sizes in enumerate(groups,1):
        for g,size in enumerate(sizes):
            for page in range((size+5)//6):
                status={'spira.guide':1,'spira.paged':int(size>6),'spira.back':1,'spira.missing':1}
                assert at(81,205,status)==dict(kind="module",action="group",argument=-1)
                assert at(558,200,status)['argument']==0
                assert at(658,201,status)==dict(kind='module',action='goal',argument=0)
                assert at(782,201,status)==dict(kind='module',action='goal',argument=1)
                assert at(603,885,status)['argument']==1
                for row in range(6):
                    y=305+row*89
                    i=page*6+row
                    k=f'spira.row.{row}'
                    status[f'spira.note.{row}']=int(i<size)
                    # A game-owned row never toggles a manual bit.
                    assert at(104,y,status)=={}
                    if i>=size:
                        assert at(290,y,status)=={}
                        continue
                    assert at(290,y,status)['argument']==row
                    status[k]=game*10000+g*100+i
                    hit=at(104,y,status)
                    assert hit['kind']=='flag' and hit['flag']==f'spira.{game}.{g}.{i:02d}'
                    used.add(hit['flag'])
    assert used==set(flags)
    print('Six tabs, chart gestures, visits, capture controls and 250 journal bindings passed')

def check_archive(path):
    with zipfile.ZipFile(path) as z:
        assert not z.testzip()
        meta=json.loads(z.read('package.json'))
        doc=json.loads(z.read('dualscreen/manifest.json'))
        assert doc['requires_module'] is True and meta['requires_module'] is True
        assert doc['module']==meta['module']
        link=meta['module']['libraries']['android-arm64-v8a']
        entry='dualscreen/'+link['path']
        assert len(set(z.namelist()))==len(z.namelist())
        assert set(z.namelist())=={'package.json','dualscreen/manifest.json',entry,
                                    'dualscreen/licenses/Tabler-MIT.txt','dualscreen/licenses/GPL-3.0.txt','dualscreen/licenses/Barlow-OFL.txt','dualscreen/licenses/Spectral-OFL.txt'}
        data=z.read(entry)
        assert sha256(data).hexdigest()==link['sha256']
        assert data[:4]==b'\x7fELF' and data[4]==2 and int.from_bytes(data[18:20],'little')==183
        assert not any(p in data for p in (b'/Users/',b'/home/',b'SPIRAD ',b'SPIRAI4',b'SPIRAX ',b'SPIRAX2 '))
    print('Android ARM64 package content, manifest and hash passed')

if __name__=='__main__':
    import sys
    check_archive(Path(sys.argv[1]))
