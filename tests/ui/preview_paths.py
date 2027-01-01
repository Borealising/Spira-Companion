"""Test the native preview's touch targets with the generated manifest, offline."""
import argparse
import os
from pathlib import Path
import sys
import tempfile
import time
from io import BytesIO

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.preview import Preview, build


def check_launch(preview):
    def act(*command, moving=False):
        data, animated = preview.frame(list(command), pack=True)
        assert bool(animated) == moving, command
        image = Image.open(BytesIO(data))
        if not moving:
            assert image.size == (1240, 1080) and not preview.motion
            return data
        # The browser draws these exact native slices. Everything else
        # comes from the still destination page, including the touch map.
        top, height, count, interval = preview.motion
        assert height == 12 and count * interval == 150
        assert top == (971 if preview.bind('spira.sequel') else 977)
        assert image.size == (1240, 1080+count*height)
        tile = command[1]*6//1240
        band = image.crop((0, top, 1240, top+height)).convert('RGB')
        for i in range(count):
            y = 1080+i*height
            phase = image.crop((0, y, 1240, y+height)).convert('RGB')
            diff = ImageChops.difference(band, phase).getbbox()
            assert diff and 1240*tile//6+9 <= diff[0] < diff[2] <= 1240*(tile+1)//6-9
        still = act(0)
        assert Image.open(BytesIO(still)).tobytes() == image.crop((0, 0, 1240, 1080)).tobytes()
        return still

    for x, y, sequel in ((720, 125, 1), (500, 950, 0), (1100, 61, 1)):
        act(1, 0)
        act(2, x, y)
        assert preview.bind('spira.switch_game') and preview.bind('spira.sequel') == sequel
    for sequel in (0, 1):
        act(1, 0)
        assert preview.bind('spira.launcher') and not preview.bind('spira.switch_game')
        # Same x, opposite sides of the diagonal.
        act(2, 620, 400 if sequel else 730)
        assert preview.bind('spira.switch_game') and preview.bind('spira.sequel') != sequel
        act(2, 961 + 164*sequel, 82)
        assert preview.bind('spira.sequel') == sequel
        act(2, 961 + 164*(1-sequel), 82)
        act(2, 720, 1015, moving=True)
        # Verify launch while inspecting the other guide, before any party.
        for mode in (1, 2, 3):
            act(1, 3*sequel+mode)
            assert preview.bind('spira.sequel') == sequel and not preview.bind('spira.switch_game')
            assert bool(preview.bind('spira.hub')) == (mode != 3)
            for tab in range(6):
                x = 1240*tab//6+100
                before = act(2, x, 1015, moving=bool(tab or mode == 3))
                assert act(2, x, 1015) == before  # repeat
                for header in (961, 1125):
                    assert act(2, header, 80) == before
        # The shared switch immediately disables both themes, including after relaunch.
        act(4)
        act(2, 1035, 888)
        act(2, 315, 1015)
        act(1, 3*(1-sequel)+2)
        act(2, 720, 1015)
        act(4)
        act(2, 1035, 888)
        act(2, 720, 1015, moving=True)


def check_collections(preview):
    def act(*cmd, page=0, tab=False):
        frame, motion = preview.frame(list(cmd), pack=True)
        assert bool(motion) == tab, cmd
        if tab:
            frame, _ = preview.frame([0])
        assert preview.bind('spira.fiends') == page, cmd
        if page:
            assert not preview.bind('spira.overview') and not preview.bind('spira.back')
        return frame

    index = act(1, 9, page=1)
    first = act(2, 220, 287, page=2)
    assert act(2, 1070, 201, page=2) != first
    assert act(2, 1070, 201, page=2) == first
    assert act(2, 343, 201, page=2) != first
    assert act(2, 898, 201, page=2) == first
    assert len({act(2, 158, 887, page=2) for _ in range(3)}) == 3
    assert act(0, page=2) == first
    assert act(2, 870, 884, page=2) != first
    assert act(2, 480, 884, page=2) == first
    assert act(2, 120, 201, page=1) == index
    rows = set()
    for area in range(13):
        rows.add(act(2, 300+582*(area//7), 296+84*(area%7), page=2))
        assert act(2, 120, 201, page=1) == index
    assert len(rows) == 13
    act(2, 120, 201)
    assert preview.bind('spira.overview')
    assert act(2, 902, 201, page=1) == index
    act(2, 107, 1014, tab=True)
    assert preview.bind('spira.hub')

    roster = act(1, 10, page=3)
    cups = act(2, 765, 201, page=4)
    assert act(2, 1062, 201, page=4) != cups
    assert act(2, 460, 201, page=3) == roster
    assert act(2, 765, 201, page=4) == cups
    act(2, 120, 201)
    assert act(2, 904, 201, page=3) == roster
    act(1, 4)  # Missing save data is different from a known roster.
    act(2, 720, 1015, tab=True)
    assert act(2, 900, 201, page=3) != roster
    assert act(2, 770, 201, page=4) != cups
    act(1, 0)
    assert preview.bind('spira.launcher')


def exercise(preview, scene):
    def still(*op):
        image, moving = preview.frame(list(op))
        assert not moving, op
        return image

    def tap(x, y):
        return still(2, x, y)

    def tab(x):
        _, moving = preview.frame([2, x, 1015], pack=True)
        assert moving
        return still(0)

    from_launcher = preview.bind('spira.launcher')
    first_frame = home = still(1, scene)
    if from_launcher and preview.lib.launch_motion():
        assert preview.bind('spira.opening') and not preview.bind('spira.hub')
        # Run the actual desktop handoff until it exposes Home's controls.
        deadline = time.monotonic()+4
        while preview.bind('spira.opening') and time.monotonic()<deadline:
            home = still(0)
        assert preview.bind('spira.hub') and not preview.bind('spira.opening')
        assert home != first_frame
    sequel = scene == 5
    assert bool(preview.bind('spira.sequel')) == sequel
    visits = [(610, 198), (650, 340), (838, 532), (900, 715), (230, 315),
              (250, 460), (190, 610), (230, 750)]
    destinations = set()
    for x, y in visits:
        target = tap(x, y)
        assert target != home and target not in destinations
        destinations.add(target)
        assert still(4) == home
    first = tap(650, 340)
    if sequel:
        assert not preview.bind('spira.profile') and not preview.bind('spira.modes')
        assert tap(590, 202) == tap(760, 202) == first
        assert still(4) == home
    else:
        # The preview shortcuts must lead to the same native screens as a
        # portrait tap. Page inside Modes independently of the ally arrows.
        assert preview.bind('spira.profile') and not preview.bind('spira.modes')
        growth = tap(590, 202)
        assert growth != first and tap(590, 202) == growth
        assert preview.lib.profile_panel() == 1
        assert tap(1010, 882) == growth
        assert tap(1150, 203) != growth and tap(928, 203) == growth
        assert still(1, 7) == growth
        modes = tap(762, 203)
        assert preview.bind('spira.modes') and modes != growth
        assert still(1, 8) == modes and preview.lib.profile_panel() == 2
        middle = tap(1030, 885)
        last = tap(1030, 885)
        assert len({modes, middle, last}) == 3
        assert tap(928, 203) != last and tap(1150, 203) == last
        assert tap(1030, 885) == modes and tap(150, 885) == last
        assert tap(395, 203) == first and not preview.bind('spira.modes')
        assert preview.lib.profile_panel() == 0
        assert still(4) == home and preview.lib.profile_panel() == -1
        # The outer edges of every full portrait must still select the
        # corresponding ally. Back returns to the same page, even in battle.
        for fighting in (False, True):
            front = still(1, scene + 1) if fighting else tab(315)
            profiles = set()
            for count, points in ((3, [(46, 262), (130, 543), (221, 823)]),
                                  (2, [(46, 262), (319, 823)])):
                page = front if count == 3 else tap(1150, 202)
                assert preview.bind('spira.members') == count
                for x, y in points:
                    profile = tap(x, y)
                    assert preview.bind('spira.members') == 4 and profile not in profiles
                    profiles.add(profile)
                    assert tap(590, 202) != profile and tap(762, 202) != profile
                    assert preview.bind('spira.modes')
                    assert tap(113, 201) == page
                    assert not preview.bind('spira.profile') and not preview.bind('spira.modes')
            assert tap(927, 203) == front
        assert still(1, scene) == home
    tab(720)  # Journal
    tap(335, 480)
    before = tap(360, 385)
    revealed = tap(385, 886)
    hint = tap(385, 886)
    assert revealed != before and hint != revealed
    assert tap(385, 886) == revealed
    assert tap(360, 385) == before
    pinned = tap(650, 198)
    assert pinned != before
    assert tap(780, 201) != pinned
    shortcut = tab(110)
    assert home != shortcut
    assert still(1, scene) == shortcut
    assert tap(300, 319) == pinned
    assert tap(660, 201) == before
    assert tab(110) == home

    latest = tap(300, 602)
    assert preview.bind('spira.older')
    assert tap(601, 295) != latest
    assert preview.bind('spira.newer')
    assert tap(900, 294) == latest
    gear = tap(425, 203)
    compare = tap(666, 450)
    assert compare != gear
    assert tap(1140, 288) != compare
    tap(144, 311)

    tab(515)  # Map
    region = tap(286, 205)
    assert preview.bind('spira.service')
    assert tap(971, 884) != region
    tap(540, 206)  # Here
    if preview.bind('spira.floor'):
        tap(407, 206)
        tap(1146, 889)  # Inspect a local actor.
    assert preview.bind('spira.memory')
    tap(1140, 205)
    original = still(3, -66, -31)
    camera = preview.zoom, preview.pan
    assert camera[0] > 1
    prompt = tap(709, 200)
    assert preview.bind('spira.confirm') and prompt != original
    assert tap(1136, 201) == prompt and still(3, 24, 40) == prompt
    assert tap(407, 648) == original and (preview.zoom, preview.pan) == camera
    tap(709, 200)
    assert tap(804, 654) != original and not preview.bind('spira.confirm')
    assert preview.zoom == 1


def check_controls(preview):
    """Drive only published widgets. Never call a native command by name."""
    lib = preview.lib
    value, stage = lib.practice_value, lib.practice_panel
    browse, target, review, guide, done = 0, 1, 2, 6, 7
    use, confirm, back = (1053, 870), (180, 870), (1070, 870)

    def enter(*command):
        preview.frame(list(command), pack=True)

    def tap(x, y):
        enter(2, x, y)

    def selected(key, expected):
        enter(6, key)
        focused = preview.focus and preview.focus['on_tap']
        assert focused == expected, (key, expected, focused, stage())
        assert not preview.focus or preview.focus in preview.candidates()

    def accept():
        assert stage() == review
        tap(*confirm)
        assert stage() == done and value(0, 0) == 4
        tap(*back)
        assert stage() == browse

    for scene in (11, 12):
        sequel = scene == 12
        # Arrow navigation wraps. A held confirm cannot inherit the Use
        # button when a modal opens. Every review defaults to Back.
        enter(1, scene)
        assert stage() == browse and value(3, 0x2000) == 32
        hp = value(1, 0)
        selected(3, 'tab.5')
        selected(-1, 'kit.0')
        selected(2, 'kit.2')
        assert stage() == target and not preview.bind('spira.kit.5')  # KO
        selected(1, 'kit.3')
        selected(2, 'kit.2')
        assert stage() == review and value(1, 0) == hp
        selected(1, 'kit.1')
        selected(2, 'kit.2')
        assert stage() == done and value(1, 0) == (739 if sequel else 520)
        assert value(3, 0x2000) == 31
        selected(2, 'kit.0')
        selected(0, None)

        # Shortcuts retain the chosen ally and gear slot. A fallen member
        # prompts Phoenix Down, and spending the final copy removes its row.
        enter(4)
        tap(650, 700)
        assert preview.bind('spira.statusitems') and preview.bind('spira.statusgear')
        tap(800, 432)
        assert stage() == browse and not value(1, 2) and value(3, 0x2006) == 1
        tap(*use)
        assert stage() == target and preview.bind('spira.kit.5') and not preview.bind('spira.kit.3')
        tap(700, 335)  # invalid ally
        assert stage() == target
        tap(700, 706)
        tap(*back)
        assert stage() == target and not value(1, 2)
        tap(700, 706)
        accept()
        assert value(1, 2) > 0 and not value(3, 0x2006)
        enter(4)
        tap(650, 525)
        tap(920, 770)
        assert stage() == browse and preview.bind('spira.outfit')
        previous = value(4, 3)
        tap(708, 591)
        tap(*use)
        accept()
        assert previous and value(4, 3) == (0x9006 if sequel else 0x507b)
        assert value(4, 2) == (0x9002 if sequel else 0x5045)
        if sequel:
            assert value(5, 0x9006) == 2 and value(5, previous) == 1
            tap(*use)
            accept()
            assert not value(4, 3) and value(5, 0x9006) == 3
        else:
            # Weapons stay equipped until a replacement is selected.
            assert not preview.bind('spira.kit.0')
            tap(137, 545)
            tap(705, 590)
            tap(*use)
            accept()
            assert value(4, 2) == 0x5046
            # Lulu has full HP but a depleted MP gauge. Choose a reserve.
            tap(176, 199)
            tap(300, 647)
            tap(*use)
            tap(350, 735)
            assert preview.bind('spira.kit.3') and not preview.bind('spira.kit.4')
            tap(701, 330)
            accept()
            assert value(2, 3) == 95 and value(3, 0x2004) == 19

        # A different sample game/session or Home must discard the review.
        enter(1, scene)
        tap(*use)
        tap(610, 317)
        enter(4)
        assert stage() == -1 and preview.bind('spira.hub') and value(3, 0x2000) == 32
        for source in ((4, 6) if sequel else (1, 3)):
            enter(1, source)
            tap(922, 1016)
            assert stage() == browse and not preview.bind('spira.kit.0')
            tap(*use)
            assert stage() == browse

        # Rehearse the actual guide path. No button, including virtual A,
        # may claim a result. A separate game sample must verify success.
        enter(1, scene + 2)
        tap(*use)
        tap(610, 316)
        tap(*confirm)
        assert stage() == guide and not lib.practice_count()
        enter(7, 1)
        assert stage() == guide
        keys = [(326, 330), (324, 682), (150, 522), (490, 515),
                (1075, 521), (910, 680), (900, 336), (735, 511)]
        for i, point in enumerate(keys):
            tap(*point)
            assert (lib.practice_press(), lib.practice_count()) == (8 + i, i + 1)
            assert stage() == guide and value(3, 0x2000) == 32 and value(1, 0) == hp
        enter(7, 1)
        assert stage() == done and value(3, 0x2000) == 31
        enter(7, 1)
        assert value(3, 0x2000) == 31  # no replay
        tap(*back)
        selected(3, 'tab.5')
        selected(-1, 'kit.0')
        selected(2, 'kit.2')
        selected(1, 'kit.3' if sequel else 'kit.4')
        selected(2, 'kit.2')
        selected(1, 'kit.1')
        selected(2, 'kit.2')
        assert stage() == guide and not lib.practice_count()
        selected(0, None)
        assert stage() == browse and not preview.bind('spira.kit.12')
    enter(1, 0)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--peanuts', type=Path, default=ROOT.parent / 'peanuts-native')
    peanuts = parser.parse_args().peanuts.resolve()
    os.chdir(ROOT)
    with tempfile.TemporaryDirectory(prefix='spira-ui-') as tmp:
        preview = Preview(build(Path(tmp), peanuts))
        check_launch(preview)
        check_collections(preview)
        check_controls(preview)
        for field in (2, 5):
            exercise(preview, field)
    print('Both games passed launch, tabs, motion, Home, Journal, reports, inventory, gear, controller and map prompts. '
          'X passed Growth, Modes and Monster Arena. X-2 passed Creature Creator.')
