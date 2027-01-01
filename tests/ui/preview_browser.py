"""Optional browser checks using only sample data and generic art.

Install Playwright and its Chromium first, or supply a local Chromium
executable with --browser. No installed game or Android device is used.
"""
import argparse
import os
from pathlib import Path
import sys
import tempfile
from threading import Thread

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.preview import Handler, Preview, ThreadingHTTPServer, build

PAD = """
window.testPad = {mapping:'standard', connected:true, axes:[0,0],
    buttons:Array.from({length:17},()=>({pressed:false}))};
Object.defineProperty(navigator,'getGamepads',{value:()=>[window.testPad]});
window.samplePad = async (...keys)=>{
    testPad.buttons.forEach((button,i)=>button.pressed=keys.includes(i));
    testPad.axes = [keys.includes('left')?-1:0, keys.includes('down')?1:0];
    await new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done)));
};
"""


def exercise(page, server):
    page.add_init_script(PAD)
    failures = []
    frames = []
    page.on('pageerror', lambda error: failures.append(str(error)))

    def inspect(response):
        if response.url.endswith('/frame'):
            frames.append((response.status, response.headers.get('x-spira-focus')))

    page.on('response', inspect)
    panel = server.preview
    stage = panel.lib.practice_panel

    def settle():
        page.evaluate('async()=>await queue')
        assert not failures and not page.locator('.error').count(), (failures, frames[-2:])

    def pulse(*buttons):
        page.evaluate('keys=>samplePad(...keys)', buttons)
        page.evaluate('samplePad()')
        settle()

    def key(name):
        page.keyboard.press(name)
        settle()

    def focused(action):
        assert panel.focus and panel.focus['on_tap'] == action, (action, frames[-2:])
        assert page.locator('#focus-ring').is_visible()
        assert frames[-1][1] == ','.join(map(str, panel.focus['rect']))

    for game in ('x', 'x2'):
        page.goto(f'http://127.0.0.1:{server.server_port}/#{game}-loadout')
        page.locator('#lab').wait_for()
        settle()
        assert stage() == 0 and panel.lib.practice_count() == -1
        key('ArrowRight')
        focused('tab.5')  # programmatic focus must not advance twice
        key('ArrowLeft')
        focused('kit.0')
        assert frames[-1][0] == 204  # moving the frame requires no new image
        key('Enter')
        focused('kit.2')
        key('ArrowDown')
        key('Space')
        assert stage() == 2  # Review
        key('ArrowDown')
        key('Enter')
        assert stage() == 7 and panel.lib.practice_value(3, 0x2000) == 31
        key('Enter')
        key('Escape')
        assert not panel.focus and page.locator('#focus-ring').is_hidden()

        page.locator('#rehearse').click()
        settle()
        assert stage() == 0 and panel.lib.practice_count() == 0
        pulse(8, 7)  # standard gamepad Back + right trigger
        focused('tab.5')
        pulse('left')
        pulse(1)
        focused('kit.2')
        pulse('down')
        pulse(1)
        focused('kit.2')
        pulse(15)
        pulse(1)
        focused('kit.2')  # Stop must never move onto a virtual game button
        assert stage() == 6 and panel.lib.practice_count() == 0
        for _ in range(9):
            pulse(15)
            if panel.focus['on_tap'] == 'kit.12':
                break
        focused('kit.12')
        page.evaluate('samplePad(1)')
        # Keep A held for several frames beyond the normal repeat interval.
        page.wait_for_timeout(640)
        page.evaluate('samplePad()')
        settle()
        assert panel.lib.practice_press() == 12 and panel.lib.practice_count() == 1
        assert panel.lib.practice_value(3, 0x2000) == 32
        # A tall tablet and the two-column layout must fit both the
        # input trace and the Stop button, including an active result.
        page.set_viewport_size({'width': 760, 'height': 840})
        assert page.evaluate('document.documentElement.scrollHeight<=innerHeight')
        page.set_viewport_size({'width': 1280, 'height': 720})
        pulse(0)  # A physical B gives control back to the game.
        assert stage() == 0 and not panel.focus
        pulse(8, 7)
        page.evaluate("window.dispatchEvent(new Event('gamepaddisconnected'))")
        settle()
        assert not panel.focus

    for width, height in ((1280, 720), (800, 600), (430, 860), (390, 844), (320, 740)):
        page.set_viewport_size({'width': width, 'height': height})
        assert page.evaluate("""()=>{
            const root=document.documentElement;
            const buttons=[...document.querySelectorAll('button, select')];
            return root.scrollWidth<=innerWidth && root.scrollHeight<=innerHeight &&
                buttons.every(el=>!el.clientWidth || el.scrollWidth<=el.clientWidth+2);
        }"""), (width, height)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peanuts', type=Path, default=ROOT.parent / 'peanuts-native')
    parser.add_argument('--browser', type=Path)
    options = parser.parse_args()
    peanuts = options.peanuts.resolve()
    chromium = str(options.browser.resolve()) if options.browser else None
    os.chdir(ROOT)
    with tempfile.TemporaryDirectory(prefix='spira-browser-') as tmp, \
            ThreadingHTTPServer(('127.0.0.1', 0), Handler) as server:
        server.preview = Preview(build(Path(tmp), peanuts))
        worker = Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            with sync_playwright() as pw:
                browser = pw.chromium.launch(executable_path=chromium, headless=True)
                try:
                    exercise(browser.new_page(reduced_motion='reduce'), server)
                finally:
                    browser.close()
        finally:
            server.shutdown()
            worker.join()
    print('Keyboard, standard gamepad, controller handoff and responsive layout passed for X and X-2.')


if __name__ == '__main__':
    main()
