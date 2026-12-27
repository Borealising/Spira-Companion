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
        lib.render.argtypes = [ct.c_double] * 3
        lib.render.restype = ct.c_void_p
        groups = [[lib.group_size(game, g) for g in range(8)] for game in range(2)]
        _, panel = manifest(VERSION, '0'*64, groups)
        self.actions = panel['actions']
        self.widgets = panel['pages'][0]['widgets']
        self.chart = next(w['rect'] for w in self.widgets if w.get('pan_zoom'))
        self.reset = None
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

    def frame(self, command):
        if command == [4]:
            self.lib.home()
        elif command == [0]:
            pass
        elif len(command) == 2 and command[0] == 1 and 0 <= command[1] <= 6:
            self.camera(1)
            self.lib.scene(command[1])
        elif len(command) == 3 and command[0] == 2:
            self.hit(*command[1:])
        elif len(command) == 3 and command[0] == 3:
            if self.bind('spira.picture'):
                self.camera(self.zoom, *command[1:])
        else:
            raise ValueError
        # The image worker acknowledges each publication synchronously here.
        # Drain the host's settle ticks before re-enabling taps on a still.
        for _ in range(3):
            ptr = self.lib.render(self.zoom, *self.pan)
            if not ptr:
                raise RuntimeError('Missing module frame')
            moving = self.bind('spira.animating')
            if moving:
                break
        frame = Image.frombytes('RGBA', (1240, 1080), ct.string_at(ptr, 1240*1080*4))
        reset = self.bind('spira.reset')
        if self.reset != reset or not self.bind('spira.picture'):
            self.reset = reset
            self.camera(1)
        if self.zoom > 1:
            x, y, w, h = self.chart
            left, top = x+self.pan[0], y+self.pan[1]
            box = left, top, left+w/self.zoom, top+h/self.zoom
            frame.paste(frame.resize((w, h), Image.Resampling.BILINEAR, box), (x, y))
        buf = BytesIO()
        if moving:
            frame.convert('RGB').save(buf, 'JPEG', quality=92)
        else:
            frame.save(buf, 'PNG', compress_level=2)
        return buf.getvalue(), moving


HTML = """<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Spira · Interactive preview</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at 12% 15%,#18314e,transparent 65%),
 radial-gradient(ellipse at 97% 78%,#361832,transparent 65%),#080d19;
 min-height:100dvh;color:#f1eef9;font:15px system-ui;display:grid;place-content:center}
main{display:grid;grid-template-columns:210px auto;gap:32px;align-items:center;padding:20px}
h1{font:italic 50px Georgia,serif;margin:0 0 4px}
small{color:#b9c6df;line-height:1.5}
h2{font:600 12px system-ui;text-transform:uppercase;letter-spacing:2px;margin:30px 0 10px;color:#f4ce89}
button{display:block;width:100%;text-align:left;padding:10px 14px;font:inherit;color:#c8d9ee;
 border:1px solid transparent;background:none;border-radius:5px;cursor:pointer}
button:hover{background:#ffffff12}
button[aria-pressed=true]{border-color:#82c7e9;color:white;background:#287faf52}
section:last-of-type button[aria-pressed=true]{background:#a84a7952;border-color:#f398bf}
button:disabled{opacity:.4;cursor:default}
canvas{display:block;width:min(72vw,108dvh,1240px);height:auto;touch-action:none;cursor:pointer;
 box-shadow:0 16px 60px #01040f80;outline:1px solid #abbfe644}
@media(max-width:840px),(max-height:600px){
 main{grid-template-columns:1fr;gap:14px;padding:12px}
 aside{display:flex;flex-wrap:wrap;gap:6px;align-items:center;max-width:95vw}
 h1{font-size:26px}h2{font-size:10px;margin:0 auto 0 0}button{width:auto;padding:5px 9px;font-size:14px}
 section{width:100%;display:flex;align-items:center}canvas{width:min(95vw,88dvh);justify-self:center}}
</style>
<main>
<aside>
<h1>Spira</h1>
<small>__VERSION__ · Sample data<br>Default artwork</small>
<button id="home">Home</button>
<button data-id="0">Launch menu</button>
<section><h2>Final Fantasy X</h2>
<button data-id="1">Title</button><button data-id="2">Field</button><button data-id="3">Battle</button></section>
<section><h2>Final Fantasy X-2</h2>
<button data-id="4">Title</button><button data-id="5">Field</button><button data-id="6">Battle</button></section>
</aside>
<canvas width="1240" height="1080" aria-label="Interactive lower screen"></canvas>
</main>
<script>
const panel=document.querySelector('canvas'),ctx=panel.getContext('2d');
let busy=false,down=null;
async function show(...command){
 if(busy)return;
 busy=true;
 if(command[0]===1)document.querySelector('#home').disabled=command[1]===0;
 if(command[0]===1)document.querySelectorAll('[data-id]').forEach(b=>b.setAttribute('aria-pressed',Number(b.dataset.id)===command[1]));
 try{
  for(;;){
   const start=performance.now();
   const r=await fetch('/frame',{method:'POST',headers:{'X-Spira':'preview'},body:command.join(',')});
   if(!r.ok)throw Error('Renderer unavailable');
   const img=await createImageBitmap(await r.blob());
   ctx.drawImage(img,0,0);img.close();
   document.querySelector('#home').disabled=r.headers.get('X-Launcher')==='1';
   if(!Number(r.headers.get('X-Moving')))break;
   await new Promise(resolve=>setTimeout(resolve,Math.max(0,30+start-performance.now())));
   command=[0];
  }
 }catch(e){document.querySelector('small').textContent='Preview disconnected. Restart and reload.'}
 finally{busy=false}
}
document.querySelectorAll('[data-id]').forEach(b=>b.onclick=()=>show(1,Number(b.dataset.id)));
document.querySelector('#home').onclick=()=>show(4);
function point(e){
 const r=panel.getBoundingClientRect();
 return [Math.floor((e.clientX-r.left)*1240/r.width),Math.floor((e.clientY-r.top)*1080/r.height)];
}
panel.onpointerdown=e=>{if(!busy){panel.setPointerCapture(e.pointerId);down=point(e)}};
panel.onpointercancel=()=>down=null;
panel.onpointerup=e=>{
 if(!down)return;
 const [x,y]=point(e),[a,b]=down;
 down=null;
 if(a>=44&&a<1196&&b>=258&&b<822&&Math.hypot(a-x,b-y)>12)show(3,x-a,y-b);
 else show(2,x,y);
};
show(1,0);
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
        self.send_header('X-Launcher',str(getattr(self,'launcher',1)))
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
                data, moving = self.server.preview.frame(command)
                self.launcher=self.server.preview.bind("spira.launcher")
        except ValueError:
            return self.send_error(400)
        self.send(data, 'image/jpeg' if moving else 'image/png', moving)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peanuts', type=Path, default=ROOT.parent/'peanuts-native')
    parser.add_argument('--port', type=int, default=8250)
    opts = parser.parse_args()
    peanuts = opts.peanuts.resolve()
    os.chdir(ROOT)
    with tempfile.TemporaryDirectory(prefix='spira-preview-') as tmp:
        preview = Preview(build(Path(tmp), peanuts))
    with ThreadingHTTPServer(('127.0.0.1', opts.port), Handler) as server:
        server.preview = preview
        print(f'Preview ready at http://127.0.0.1:{server.server_port}/', flush=True)
        server.serve_forever()
