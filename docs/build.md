# Build and preview Spira

You need a C++17 compiler, Python with a virtual environment, zlib development headers, the Android NDK and a checkout of Peanuts Native containing its [DSMod headers](https://github.com/igawa6/peanuts-native/tree/13d0a2f2f8aafbc8cb696781ba25f52c5e8677fb/engine/peanuts/rt/mods). Development used Python 3.14 and NDK `28.2.13676358` on macOS. A neighboring `peanuts-native` directory works by default, or pass `--peanuts /path/to/peanuts-native` on each build command.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python tools/fetch_fonts.py
python build.py --host-only --preview previews
python build.py --ndk /path/to/android-ndk
```

The font setup downloads three pinned, SHA-256-checked typefaces from [Google Fonts](https://github.com/google/fonts). With the dependencies and fonts installed the build runs offline. The previews use invented data and drawn emblems. Both build commands run the host tests. The Android build also checks its exported symbols, manifest and archive.

For an interactive preview, run `python tools/preview.py` after installing the host dependencies. Open [Launch menu](http://127.0.0.1:8250/#launch), [X Home](http://127.0.0.1:8250/#x-field), [Growth](http://127.0.0.1:8250/#x-growth), [Modes](http://127.0.0.1:8250/#x-modes) or [X-2 Home](http://127.0.0.1:8250/#x2-field). The sidebar simulates the game on the top screen. **Title** tests automatic selection before a party loads. **Field** loads a sample journey and **Battle** opens a fight. Tap the lower screen to use the native controls. **Slow ×4** and **Still** affect only preview playback.

Open [Monster Arena](http://127.0.0.1:8250/#x-arena) or [Creature Creator](http://127.0.0.1:8250/#x2-creatures) to try the collection controls. [X-2 Battle](http://127.0.0.1:8250/#x2-battle) shows a hit, a heal and an MP cost together. The standalone preview uses the module's renderer and touch layout with invented readings and default artwork. Checkmarks, goals, visits and the Transitions setting stay in memory until you stop the preview. No phone or game installation is needed.

The [launcher guide](1.3.0.md) covers keyboard navigation and reduced motion. The default preview needs no game files. For optional local artwork and silent video, pass the directories you already have access to with `--romfs` and, for add-on data, `--aoc`. Install PyAV in your virtual environment for video. With readable clips, both sides play automatically. Choose **Title** for either game to preview the handoff to Home.

```sh
python -m pip install av
python tools/preview.py --romfs /path/to/local/romfs --aoc /path/to/local/add-on
```

Keep those directories outside this checkout. The preview serves rendered frames on the loopback interface. The Android module reads supported media through the companion host and uses Android's own decoder.

## Install your build

Copy `dist/0100BC300CB48000-Spira-1.3.0.dsmod.zip` to your handheld and follow the [install steps](../README.md#build-and-install).
