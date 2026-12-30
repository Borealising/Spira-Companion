#!/usr/bin/env python3
"""Run one local interactive preview with synthetic party, travel and battle data.

Run python3 tools/preview.py after the usual host build setup. No Android
device, game, save, NDK or network service is required. Restart to rebuild.
"""
import argparse
import ctypes as ct
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
import os
from pathlib import Path
import sys
import tempfile
from threading import Lock

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build import ROOT, FLAGS, UI, VERSION, fetch_fonts, lettering, manifest, run


def build(path, peanuts):
    fetch_fonts.prepare(ROOT / 'fonts')
    lettering.bake(path)
    sdk = peanuts / 'engine/peanuts/rt/mods'
    sources = sorted(Path('src/x').glob('*.cpp')) + sorted(Path('src/x2').glob('*.cpp'))
    out = path / 'preview.so'
    run([os.getenv('CXX', 'c++'), *FLAGS, '-fvisibility=default', '-shared', '-fPIC',
         '-I'+str(path), '-I'+str(sdk), '-Isrc', 'tools/preview.cpp', path/'glyphs.cpp',
         *UI, *sources, '-lz', '-o', out])
    return out


class Preview:
    def __init__(self, library):
        lib = self.lib = ct.CDLL(str(library))
        lib.tap.argtypes = [ct.c_char_p, ct.c_int64]
        lib.binding.restype = ct.c_int64
        lib.render.argtypes = [ct.c_double] * 3 + [ct.c_int]
        lib.render.restype = ct.c_void_p
        groups = [[lib.group_size(game, g) for g in range(8)] for game in range(2)]
        _, panel = manifest(VERSION, '0'*64, groups)
        self.actions = panel['actions']
        self.widgets = panel['pages'][0]['widgets']
        self.chart = next(w['rect'] for w in self.widgets if w.get('id')=='spira-chart')
        self.reset = None
        self.interval = lib.phase_ms()
        self.steps = lib.phase_count()
        self.band = lib.phase_height()
        self.motion = None
        self.camera(1)
        lib.scene(0)

    def bind(self, key):
        return self.lib.binding(key.encode())

    def camera(self, zoom, dx=0, dy=0):
        self.zoom = min(4, max(1, zoom))
        self.pan = [min(span*(1-1/self.zoom), max(0, pos-delta/self.zoom))
                    for span, delta, pos in zip(self.chart[2:], (dx, dy), getattr(self, 'pan', (0, 0)))]

    def hit(self, x, y):
        for w in reversed(self.widgets):
            left, top, width, height = w['rect']
            if 'on_tap' not in w or not (left <= x < left+width and top <= y < top+height):
                continue
            if 'need_bind' in w and not self.bind(w['need_bind']):
                continue
            if 'hide_bind' in w and not w['keep_min'] <= self.bind(w['hide_bind']) <= w['keep_max']:
                continue
            a = self.actions[w['on_tap']]
            if a['kind'] == 'flag':
                self.lib.mark(a['flag'].encode())
            elif a['kind'] == 'module':
                arg = a['argument']
                if arg == '$payload':
                    arg = ((x-left) << 32) | (y-top)
                self.lib.tap(a['action'].encode(), arg)
            elif a['kind'] == 'view_reset':
                self.camera(1)
            elif a['kind'] == 'view_zoom_step':
                old = self.zoom
                new = min(4, max(1, old*a['factor']))
                scale = (1-new/old)*0.5
                self.camera(new, self.chart[2]*scale, self.chart[3]*scale)
            break

    def render(self, phase=-1):
        addr = self.lib.render(self.zoom, *self.pan, phase)
        if not addr:
            raise RuntimeError('Missing module frame')
        return addr

    def frame(self, command, *, pack=False):
        if command == [4]:
            self.lib.home()
        elif command == [0]:
            pass
        elif (len(command) in (2, 3) and command[0] == 1 and 0 <= command[1] <= 10
              and (len(command) == 2 or command[2] in (0, 1))):
            self.camera(1)
            self.lib.highlight(0, command[2] if len(command) == 3 else 0)
            self.lib.scene(command[1])
        elif len(command) == 3 and command[0] == 2:
            self.hit(*command[1:])
        elif len(command) == 3 and command[0] == 3:
            if self.bind('spira.picture'):
                self.camera(self.zoom, *command[1:])
        elif (len(command) == 3 and command[0] == 5 and command[1] in (0, 1, 2)
              and command[2] in (0, 1)):
            self.lib.highlight(*command[1:])
        elif len(command) == 2 and command[0] == 6 and 0 <= command[1] <= 12:
            self.lib.order_event(command[1])
        else:
            raise ValueError
        # The image worker acknowledges each publication synchronously here.
        # Drain the host's settle ticks before re-enabling taps on a still.
        for _ in range(3):
            ptr = self.render()
            moving = self.bind('spira.animating')
            if moving or command[0] == 5:
                break
        # Send one lossless destination image and just the changing rows
        # from each native frame. Network and PNG latency cannot stretch
        # the effect or produce JPEG flashes across the rest of the screen.
        self.motion = None
        strips = []
        if moving and pack:
            top = self.lib.phase_top()
            self.motion = (top, self.band, self.steps, self.interval)
            for step in range(self.steps):
                if step:
                    ptr = self.render(step)
                strips.append(ct.string_at(ptr+top*1240*4, self.band*1240*4))
            ptr = self.render(self.steps)
        frame = Image.frombytes('RGBA', (1240, 1080), ct.string_at(ptr, 1240*1080*4))
        reset = self.bind('spira.reset')
        picture = self.bind('spira.picture')
        if self.reset != reset or not (picture or self.bind('spira.confirm')):
            self.reset = reset
            self.camera(1)
        if picture and self.zoom > 1:
            x, y, w, h = self.chart
            left, top = x+self.pan[0], y+self.pan[1]
            box = left, top, left+w/self.zoom, top+h/self.zoom
            frame.paste(frame.resize((w, h), Image.Resampling.BILINEAR, box), (x, y))
        if strips:
            extra = self.band*self.steps
            result = Image.new('RGBA', (1240, 1080+extra))
            result.paste(frame)
            result.paste(Image.frombytes('RGBA', (1240, extra), b''.join(strips)), (0, 1080))
            frame = result
        buf = BytesIO()
        if pack and command[0] == 5 and self.lib.launching():
            frame.convert('RGB').save(buf, 'JPEG', quality=92, subsampling=0)
        else:
            frame.save(buf, 'PNG', compress_level=1)
        return buf.getvalue(), moving


HTML = """<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Spira · Interactive preview</title>
<style>
*{box-sizing:border-box}
:root{color-scheme:dark;--ink:#f5f6ff;--muted:#bbc7de;--gold:#ffd690;--sky:#afe0ff;--rose:#ffb9cb}
body{margin:0;background:radial-gradient(ellipse at 10% 12%,#182e4c,transparent 62%),
 radial-gradient(ellipse at 93% 92%,#311a31,transparent 62%),#090f1e;
 min-height:100dvh;color:var(--ink);font:14px/1.48 system-ui,sans-serif;display:grid;place-content:center}
main{display:grid;grid-template-columns:236px min-content;gap:clamp(16px,3vw,50px);align-items:center;padding:18px}
header{margin-bottom:26px}
h1{font:italic 50px/1.2 Georgia,serif;margin:0 0 5px;letter-spacing:-1px}
small{font-size:13px;line-height:1.55;color:var(--muted)}
h2{font:600 11px system-ui;text-transform:uppercase;letter-spacing:1.9px;margin:0 0 10px;color:var(--gold)}
section{--accent:var(--sky);margin:17px 0}
section+section{--accent:var(--rose)}
h3{font-size:14px;font-weight:560;margin:0 0 8px;color:var(--accent)}
.row{display:flex;gap:5px}
section .row+.row{margin-top:5px}
button,select{border:1px solid #acbfe433;font:inherit;color:var(--ink);background:#0a0f2055;
 border-radius:6px;cursor:pointer;padding:9px 6px;min-width:0}
button{flex:1}
button:hover,select:hover{background:#ffffff10}
#practice{margin-top:12px;grid-column:1/-1}
#practice select{flex:4;width:100%}
#practice .row{margin:5px 0}
#practice button{min-width:48px}
@media(max-width:760px){#practice{grid-row:5;margin:0}#practice small{display:none}}
button:focus-visible,select:focus-visible{outline:2px solid var(--gold);outline-offset:2px}
button[aria-pressed=true]{color:var(--accent,var(--gold));border-color:currentColor;background:#ffffff0f}
button:disabled{opacity:.42;cursor:default}
label{border-top:1px solid #c1cfed29;padding-top:15px;margin-top:24px;display:flex;
 align-items:center;justify-content:space-between;color:var(--muted)}
select{padding:7px 8px}
p{font-size:13px;color:var(--muted);margin:12px 0 0;max-width:32ch;min-height:3em}
canvas{display:block;width:min(calc(97vw - 280px),calc(114.8dvh - 44px),1240px);height:auto;
 touch-action:none;cursor:pointer;box-shadow:0 16px 60px #01040f80;outline:1px solid #abbfe644}
.screen{position:relative;justify-self:center}
#guides{position:absolute;inset:0;--a:64.516%;--z:35.484%}
#guides button{position:absolute;inset:0;width:100%;height:100%;border:0;background:none;
 outline:0;touch-action:manipulation;border-radius:0;box-shadow:none;padding:0}
#guides button:first-child{clip-path:polygon(0 0,var(--a) 0,var(--z) 100%,0 100%)}
#guides button:nth-child(2){clip-path:polygon(var(--a) 0,100% 0,100% 100%,var(--z) 100%)}
#guides button:last-child{inset:0 0 auto auto;width:22.58%;height:10.648%}
#guides button:focus-visible{box-shadow:inset 0 0 0 3px var(--gold)}
@media (max-height:635px) and (min-width:761px){
 header{margin:0 0 10px}h1{font-size:32px}button{padding:6px}section,label{margin:10px 0}label{padding-top:9px}
 h2,h3,p{margin:5px 0}}
@media(max-width:760px){
 main{grid-template-columns:min-content;gap:12px;padding:10px}
 aside{display:grid;grid-template-columns:1fr 1fr;gap:9px}
 header{grid-column:1/-1;display:flex;justify-content:space-between;align-items:center;margin:0}
 h1{font-size:30px}small{font-size:11px;text-align:right}h2,p{display:none}
 aside>.row{grid-column:1/-1;grid-row:2}
 section{margin:0;grid-row:3;grid-column:2}
 section:first-of-type{grid-column:1;grid-row:3/5}
 section .row+.row{margin-top:9px}
 h3{font-size:12px;margin-bottom:4px}button,select{font-size:12px;padding:8px 2px}
 label{grid-row:4;grid-column:2;font-size:12px;margin:0;padding:0;border:0;justify-content:space-between;gap:5px}
 .row{gap:3px}canvas{width:min(95vw, max(95dvh,340px));justify-self:center}
 aside:has(.error) p{display:block;grid-column:1/-1}}
</style>
<main>
<aside>
<header><h1>Spira</h1><small>__VERSION__ · Sample data<br>Default artwork</small></header>
<h2>Game simulation</h2>
<div class="row"><button data-id="0">Launch menu</button><button disabled id="home">Home</button></div>
<section><h3>Final Fantasy X</h3>
<div class="row"><button data-id="1">Title</button><button data-id="2">Field</button><button data-id="3">Battle</button></div>
<div class="row"><button data-id="7">Growth</button><button data-id="8">Modes</button></div>
<div class="row"><button data-id="9">Monster Arena</button></div></section>
<section><h3>Final Fantasy X-2</h3>
<div class="row"><button data-id="4">Title</button><button data-id="5">Field</button><button data-id="6">Battle</button></div>
<div class="row"><button data-id="10">Creature Creator</button></div></section>
<label>Motion<select id="speed" aria-label="Preview motion"><option value="1">Real time</option>
<option value="4">Slow ×4</option><option value="0">Still</option></select></label>
<div id="practice" hidden>
<h2>Practice events</h2>
<div class="row"><select id="event" aria-label="Sample event">
<option value="1">Ally knocked out</option><option value="2">Poison an ally</option>
<option value="12">Take 104 damage</option><option value="3">Last Potion</option>
<option value="4">Next attack misses</option><option value="5">Refuse next action</option>
<option value="7">Change turn</option><option value="6">Heal before confirm</option>
<option value="10">Empty MP</option><option value="11">Silence</option>
<option value="0">Controller takeover</option><option value="8">Reload clock</option>
<option value="9">Pause</option>
</select><button id="apply">Apply</button></div>
<small>Changes affect this sample only.</small>
</div>
<p role="status">Preparing the lower screen…</p>
</aside>
<div class="screen">
<canvas width="1240" height="1080" aria-label="Interactive lower screen"></canvas>
<div id="guides" role="group" aria-label="Game guides" hidden>
<button aria-label="Open Final Fantasy X guide"></button>
<button aria-label="Open Final Fantasy X-2 guide"></button>
<button aria-label="Motion" aria-pressed="true"></button>
</div>
</div>
</main>
<script>
const panel=document.querySelector('canvas'),ctx=panel.getContext('2d');
const statusLine=document.querySelector('[role=status]'),speed=document.querySelector('#speed');
const scenes=document.querySelectorAll('[data-id]'),home=document.querySelector('#home');
const samples=['launch','x-title','x-field','x-battle','x2-title','x2-field','x2-battle','x-growth','x-modes','x-arena','x2-creatures'];
let down=null,chart=null,queue=Promise.resolve(),finish=()=>{},scene=0,latest=0;
const reduce=matchMedia('(prefers-reduced-motion: reduce)');
const guides=document.querySelector('#guides'),[x,x2,toggle]=guides.children;
const practice=document.querySelector('#practice'),events=document.querySelector('#event');
document.querySelector('#apply').onclick=()=>show(6,Number(events.value));
let hot=0, timer=0;
document.addEventListener('keydown',e=>{
 if(guides.hidden||e.defaultPrevented||e.altKey||e.metaKey||e.ctrlKey||
    ![document.body,panel].includes(e.target))return;
 if(e.key==='ArrowLeft'||e.key==='ArrowRight'){
  e.preventDefault();(e.key==='ArrowLeft'?x:x2).focus();
 }
});
if(reduce.matches)speed.value='0';
function hover(side,force=false){
 if(guides.hidden||(!force&&hot===side))return;
 hot=side;
 show(5,hot,Number(speed.value==='0'));
}
speed.onchange=()=>{finish();hover(hot,true)};
reduce.onchange=()=>{speed.value=reduce.matches?'0':'1';speed.onchange()};
for(const [button,side] of [[x,1],[x2,2],[toggle,0]]){
 button.onpointerenter=e=>{if(e.pointerType!=='touch')hover(side)};
 button.onpointerdown=e=>{if(e.isPrimary&&e.button===0)hover(side)};
 button.onfocus=()=>hover(side);
 button.onkeydown=e=>{
  if(['ArrowLeft','ArrowRight','Home','End'].includes(e.key)){
   e.preventDefault();
   (e.key==='ArrowLeft'||e.key==='Home'?x:x2).focus();
  }else if(e.key==='Escape'){button.blur();hover(0)}
 };
 button.onclick=()=>{
  if(side){
   show(2,side===1?180:782,994);
  }else if(speed.value==='0'){
   speed.value='1';speed.onchange();
  }else show(2,1100,61);
 };
}
guides.onpointerleave=()=>hover(x.matches(':focus-visible')?1:x2.matches(':focus-visible')?2:0);
guides.onpointercancel=()=>hover(0);
guides.onfocusout=e=>{if(!guides.contains(e.relatedTarget))hover(0)};
document.addEventListener('visibilitychange',()=>{if(document.hidden)hover(0)});
function paint(img,motion){
 finish();
 const w=panel.width,h=panel.height,scale=Number(speed.value);
 ctx.drawImage(img,0,0,w,h,0,0,w,h);
 if(!motion||!scale){img.close();return}
 const [top,rows,count,ms]=motion.split(',').map(Number);
 let request,start;
 function frame(now){
  start??=now;
  const phase=Math.floor((now-start)/(ms*scale));
  if(phase>=count){finish();return}
  ctx.drawImage(img,0,h+phase*rows,w,rows,0,top,w,rows);
  request=requestAnimationFrame(frame);
 }
 finish=()=>{
  cancelAnimationFrame(request);
  ctx.drawImage(img,0,top,w,rows,0,top,w,rows);
  img.close();finish=()=>{};
 };
 request=requestAnimationFrame(frame);
}
async function render(command,id){
 if(command[0]===5&&(id!==latest||guides.hidden))return;
 const at=performance.now();
 const r=await fetch('/frame',{method:'POST',headers:{'X-Spira':'preview'},body:command.join(',')});
 if(!r.ok)throw Error('Renderer unavailable');
 const img=await createImageBitmap(await r.blob());
 if(command[0]===5&&id!==latest){img.close();return}
 paint(img,id===latest?r.headers.get('X-Spira-Motion'):null);
 const [shift,playing,motion,shot]=r.headers.get('X-Spira-Launch').split(',').map(Number);
 const launch=r.headers.get('X-Launcher')==='1';
 if(!launch)hot=0;
 guides.hidden=!launch;
 guides.style.setProperty('--a',(800+shift)*100/1240+'%');
 guides.style.setProperty('--z',(440+shift)*100/1240+'%');
 toggle.setAttribute('aria-pressed',String(Boolean(motion)));
 if(launch&&id===latest&&playing&&!document.hidden){
  timer=setTimeout(()=>hover(hot,true),Math.max(0,(shot<0?16:48)-performance.now()+at));
 }
 if(command[0]===5)return;
 const [commands,waiting,enabled,stage]=r.headers.get('X-Spira-Orders').split(',').map(Number);
 practice.hidden=!commands;
 if(waiting&&id===latest)timer=setTimeout(()=>show(0),130);
 if(command[0]===1)scene=command[1]===10?5:command[1]>6?2:command[1];
 const detail=Number(r.headers.get('X-Spira-Profile'));
 const book=Number(r.headers.get('X-Spira-Fiends'));
 const selected=book&&scene===2?9:book&&scene===5?10:scene===2&&detail>0?6+detail:scene;
 if(id===latest){
  if(location.hash!=='#'+samples[selected])history.replaceState(null,'','#'+samples[selected]);
  scenes.forEach(b=>b.setAttribute('aria-pressed',Number(b.dataset.id)===selected));
 }
 const region=r.headers.get('X-Spira-Chart');
 chart=region?region.split(',').map(Number):null;
 home.disabled=launch;
 statusLine.className='';
 statusLine.textContent=commands?
   (command[0]===6?events.selectedOptions[0].textContent+'. Sample data only.':
    waiting?'Waiting for the simulated game response.':
    stage===3?'Choose Enable or Cancel on the lower screen.':
    enabled?'Select a command, check your target, then confirm. Tap Preview on to stop.':
    'Tap Read only on the lower screen to try the controls.'):
  chart?'Use + to zoom, then drag the map. Fit restores the full view.':
  home.disabled?'Choose a guide with the pointer or arrow keys and Enter. A game scene takes over automatically.':
  !scene?'Browsing guides. Select a game scene to follow it automatically.':
  book&&(scene===2||scene===3)?'Choose an area or change the goal to 1, 5 or 10 of each fiend.':
  book?'Switch between the roster and tournament entries.':
  detail>=0?'Use the top arrows to compare allies. Tap Party to see the formation.':
  scene===2?'Select an ally for Status or open Commands to try sample actions.':
  scene%3===1?'Title detected. Choose Field to load a sample party.':
  'Open Commands to try sample actions. Use Home to return to your party overview.';
}
function show(...command){
 finish();
 clearTimeout(timer);
 if(command[0]===1){hot=0;command[2]=Number(speed.value==='0')}
 const id=++latest;
 queue=queue.then(()=>render(command,id)).catch(()=>{
  statusLine.className='error';statusLine.textContent='Preview disconnected. Restart and reload.';
 });
}
scenes.forEach(b=>b.onclick=()=>show(1,Number(b.dataset.id)));
home.onclick=()=>show(4);
function point(e){
 const r=panel.getBoundingClientRect();
 return [Math.floor((e.clientX-r.left)*panel.width/r.width),Math.floor((e.clientY-r.top)*panel.height/r.height)];
}
panel.onpointerdown=e=>{
 if(e.isPrimary&&e.button===0){panel.setPointerCapture(e.pointerId);down=point(e)}
};
panel.onpointercancel=e=>{if(e.isPrimary)down=null};
panel.onpointerup=e=>{
 if(!down||!e.isPrimary)return;
 const [x,y]=point(e),[a,b]=down;
 down=null;
 if(chart&&a>=chart[0]&&a<chart[0]+chart[2]&&b>=chart[1]&&b<chart[1]+chart[3]&&Math.hypot(a-x,b-y)>12){
  show(3,x-a,y-b);
 }else if(x>=0&&y>=0&&x<panel.width&&y<panel.height)show(2,x,y);
};
function openScene(){
 show(1,Math.max(0,samples.indexOf(location.hash.slice(1))));
}
window.addEventListener('hashchange',openScene);
openScene();
</script></html>"""


class Handler(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    lock = Lock()

    def log_message(self, *args):
        pass

    def send(self, data, kind, moving=0):
        self.send_response(200)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('X-Moving', str(moving))
        self.send_header('X-Launcher', str(getattr(self, 'launcher', 1)))
        if hasattr(self, 'launch'):
            self.send_header('X-Spira-Launch', ','.join(map(str, self.launch)))
        self.send_header('X-Spira-Orders', getattr(self, 'orders', '0,0,0,0'))
        self.send_header('X-Spira-Profile', str(getattr(self, 'profile', -1)))
        self.send_header('X-Spira-Fiends', str(getattr(self, 'fiends', 0)))
        if getattr(self, 'motion', None):
            self.send_header('X-Spira-Motion', ','.join(map(str, self.motion)))
        if hasattr(self, 'chart'):
            self.send_header('X-Spira-Chart', ','.join(map(str, self.chart)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path != '/':
            return self.send_error(404)
        self.send(HTML.replace('__VERSION__', VERSION).encode(), 'text/html; charset=utf-8')

    def do_POST(self):
        if (self.path != '/frame' or self.headers.get('X-Spira') != 'preview' or
                self.headers.get('Host') != f'127.0.0.1:{self.server.server_port}'):
            return self.send_error(403)
        try:
            n = int(self.headers.get('Content-Length', '0'))
            if not 0 < n <= 48:
                raise ValueError
            command = list(map(int, self.rfile.read(n).split(b',')))
            with self.lock:
                preview = self.server.preview
                data, moving = preview.frame(command, pack=True)
                self.motion = preview.motion
                self.launcher = preview.bind('spira.launcher')
                self.launch = (preview.lib.launch_shift(), preview.lib.launching(),
                               preview.lib.launch_motion(), preview.lib.launch_shot())
                self.profile = preview.lib.profile_panel()
                self.orders = ','.join(map(str, (preview.lib.order_scene(), preview.lib.order_waiting(),
                                                preview.lib.order_value(1, 0), preview.lib.order_value(0, 0))))
                self.fiends = preview.bind('spira.fiends')
                if preview.bind('spira.picture'):
                    self.chart = preview.chart
                elif hasattr(self, 'chart'):
                    del self.chart
        except ValueError:
            return self.send_error(400)
        self.send(data, 'image/jpeg' if data.startswith(b'\xff\xd8') else 'image/png', moving)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peanuts', type=Path, default=ROOT.parent/'peanuts-native')
    parser.add_argument('--port', type=int, default=8250)
    parser.add_argument('--romfs', type=Path, help='optional local game data directory')
    parser.add_argument('--aoc', type=Path, help='optional local add-on data directory')
    opts = parser.parse_args()
    peanuts = opts.peanuts.resolve()
    roots = [p.resolve() if p else None for p in (opts.romfs, opts.aoc)]
    os.chdir(ROOT)
    with tempfile.TemporaryDirectory(prefix='spira-preview-') as tmp:
        preview = Preview(build(Path(tmp), peanuts))
    if any(roots):
        from tools.preview_media import mount
        if not mount(preview, *roots):
            print('PyAV unavailable. Using still illustrations.')
        HTML = HTML.replace('Default artwork','Local artwork when available')
    with ThreadingHTTPServer(('127.0.0.1', opts.port), Handler) as server:
        server.preview = preview
        print(f'Preview ready at http://127.0.0.1:{server.server_port}/', flush=True)
        server.serve_forever()
