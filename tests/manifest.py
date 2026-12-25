"""Check the touch map and the archive without game data or a running host."""
from hashlib import sha256
from pathlib import Path
import json
import re
import zipfile

def check_manifest(meta, panel, groups):
    assert meta['title_id'] == panel['title_id'] == '0100BC300CB48000'
    assert meta['min_runtime'] == panel['min_runtime'] == 25
    assert meta['module'] == panel['module'] and panel['requires_module']
    assert meta['module']['build_ids'] == ['1CE9F39DDB8A1A93D95309C346E66D9D00000000000000000000000000000000']
    assert panel['canvas_w'] == 1240 and panel['canvas_h'] == 1080
    flags = panel['persist_flags']
    assert len(set(flags)) == len(flags) == 250
    assert set(flags) == set(panel['flags'])
    assert not any(panel['flags'].values())
    assert all(re.fullmatch(r'spira\.[12]\.[0-7]\.[0-5][0-9]', k) for k in flags)
    assert len(panel['pages']) == 1
    image, *widgets = panel['pages'][0]['widgets']
    assert image['src_bind'] == 'spira.frame' and image['src_hold']
    for w in widgets:
        x,y,width,height = w['rect']
        assert 0 <= x < x+width <= 1240 and 0 <= y < y+height <= 1080
        assert min(width,height) >= 72, w
        action = panel['actions'][w['on_tap']]
        assert action['kind'] in ('flag','module')
    assert {w['on_tap'] for w in widgets} == set(panel['actions'])

    def at(x,y,status):
        def match(w):
            left,top,width,height=w['rect']
            return (left<=x<left+width and top<=y<top+height and
                    ('need_bind' not in w or status.get(w['need_bind'])) and
                    ('hide_bind' not in w or
                     w['keep_min']<=status.get(w['hide_bind'],0)<=w['keep_max']))
        hits=[panel['actions'][w['on_tap']] for w in widgets if match(w)]
        assert len(hits)<=1, (x,y,hits)
        return hits[0] if hits else {}

    for tab in range(4):
        hit=at(tab*310+155,1020,{})
        assert (hit['action'],hit['argument'])==('tab',tab)
    assert at(680,887,{'spira.history':1}) == {}
    assert at(240,890,{'spira.earlier':1})['argument']==-1
    assert at(1050,890,{'spira.later':1})['argument']==0
    used=set()
    for game,sizes in enumerate(groups,1):
        for g,size in enumerate(sizes):
            for page in range((size+5)//6):
                status={'spira.guide':1,'spira.paged':int(size>6),'spira.back':int(g!=0)}
                assert at(558,200,status)['argument']==0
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
    print('Manifest actions and all 250 touch bindings passed')

def check_archive(path):
    with zipfile.ZipFile(path) as z:
        assert not z.testzip()
        meta=json.loads(z.read('package.json'))
        doc=json.loads(z.read('dualscreen/manifest.json'))
        assert doc['module']==meta['module']
        link=meta['module']['libraries']['android-arm64-v8a']
        entry='dualscreen/'+link['path']
        assert len(set(z.namelist()))==len(z.namelist())
        assert set(z.namelist())=={'package.json','dualscreen/manifest.json',entry,
                                    'licenses/GPL-3.0.txt','licenses/Barlow-OFL.txt','licenses/Spectral-OFL.txt'}
        data=z.read(entry)
        assert sha256(data).hexdigest()==link['sha256']
        assert data[:4]==b'\x7fELF' and data[4]==2 and int.from_bytes(data[18:20],'little')==183
        assert not any(p in data for p in (b'/Users/',b'/home/',b'SPIRAD ',b'SPIRAI4',b'SPIRAX ',b'SPIRAX2 '))
    print('Android ARM64 package content, manifest and hash passed')

if __name__=='__main__':
    import sys
    check_archive(Path(sys.argv[1]))
