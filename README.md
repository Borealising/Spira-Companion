# Spira

A touch companion for **Final Fantasy X / X-2 HD Remaster** on [Peanuts Native](https://github.com/igawa6/peanuts-native). Keep the game on the top screen and use the lower screen for party stats, recent conversations and a spoiler-friendly journal. X uses a blue-grey menu with a contextual HELP strip. X-2 uses a rose menu and colored battle rows.

## Preview

### In game on AYN Thor

These are screenshots of Spira on the Thor’s lower screen during battle. With the game loaded, Spira reads character portraits, fonts, battle numbers and menu textures directly from your copy of the game.

| Final Fantasy X | Final Fantasy X-2 |
| :---: | :---: |
| ![Tidus and Auron in battle with portraits, HP, MP and Overdrive gauges](docs/screenshots/thor-party.png) | ![Rikku and Paine in battle with dressphere portraits, levels and recent HP and MP changes](docs/screenshots/thor-x2.png) |

### Default appearance without game files

When game artwork is unavailable, Spira uses its own icons, drawn panels and bundled fonts. These examples use sample data. The download includes no game files.

| Final Fantasy X · Dialogue | Final Fantasy X-2 · Collections |
| :---: | :---: |
| ![Dialogue history with initials in place of portraits](docs/screenshots/dialogue.png) | ![Outfit checklist with undiscovered names hidden](docs/screenshots/dress.png) |

[Download Spira and view installation instructions](https://github.com/Borealising/Spira-Companion/releases/latest)

## Compatibility

Spira targets the English Switch collection **1.0.0**, title ID `0100BC300CB48000`, on Android arm64 with DSMod runtime 25. It checks both the collection and the loaded game program before reading live data. It was developed on an AYN Thor with a 1240 × 1080 lower display.

## Using the lower screen

| Page | How to use it |
| --- | --- |
| **Party** | See HP, MP, active members and reserves. In combat, HP and MP sit side by side. Each bar shows the latest signed change and the maximum below it. Red means a loss and green means a gain. The number clears after about 2.5 seconds. Use the arrows for a longer party. |
| **Journey** | Follow numbered milestones. The game can confirm some milestones automatically. Tap a circle to mark a manual entry. |
| **Collections** | Pick a category, select a row and tap the bottom strip to see its name. Tap again for a hint. The circle toggles the checkmark independently. |
| **Dialogue** | Browse the current session with **Earlier**, **Later** and **Latest**. **Auto open** follows new supported subtitles from Party and returns after a pause. During combat the party stays in view. |

Choose **X** or **X-2** at the top to browse that game's notes. Tap **Party** to return to the game in progress. Wait for a save to finish loading or a new game to start before expecting party data.

### Spoiler controls

- Story titles, uncollected entries and directions start hidden. Even a completed story checkpoint stays unnamed. An item that the game confirms you own can show its name.
- Tap a row to select it, then tap **Reveal item name** or **Reveal milestone** at the bottom. Selecting another row covers the previous one. **Reveal list** opens all the names in that list until you leave it or tap **Hide list**. Hints always take a separate tap.
- There are 139 entries for X and 111 for X-2. The two checklists track selected goals separately. X-2’s story percentage comes directly from the game and is independent of the checkmarks.
- Automatic checks follow the current game state. X reads learned language volumes. X-2 reads acquired outfits. Manual checks are stored by the companion on this device and may carry across saves. They never change your game or save. The [tracker references](src/tracker/sources.md) contain spoilers.

### Live data and privacy

Spira samples about five times per second while visible. It reads the game's current combat records because field stats can remain unchanged until a fight ends. X includes the Overdrive gauge. X-2 shows a role when the reader can identify it. Spira reads available portraits, lettering, battle digits and menu graphics locally from the mounted game. When the source is unavailable, it uses drawn emblems, panels and bundled open fonts. The package contains no game artwork.

The dialogue log holds up to 96 cards per game in memory. Enable English subtitles in the game. Spira follows the current subtitle window and skips unsupported pages. It can miss a line during a fast skip or while the companion is hidden. The handling of partially translated Al Bhed text in X-2 is still unverified. To keep conversations off the Party page, open **Dialogue**, turn **Auto open** off, then return to **Party**. Closing the game clears the conversation. No network calls, save edits, game inputs or transcript files are needed during play.

## Build and install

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

1. Close the running game. Copy `dist/0100BC300CB48000-Spira-0.2.0.dsmod.zip` to the handheld. Keep the archive zipped.
2. In Peanuts Native, go to **Settings → App → Companions → Import a file**. Pick the archive you built.
3. A local package can run native code. Review the source and trust only a package you recognize. Confirm **I trust this file** and **Install** when prompted.
4. Launch the built collection. The panel follows the game you choose. See [Peanuts' companion guide](https://github.com/igawa6/peanuts-native/blob/dev/peanuts-docs/players/faq/companions.md) for screen placement and removal.

If the panel waits through gameplay, check the game version and program, then close and restart the game. For reports, include the game, package version, general situation and what differed between screens. Keep game data, artwork, dialogue, saves and private logs off the issue tracker.

## Project notes

This independent project takes inspiration from the [Eden Duo companions](https://github.com/igawa6/eden-duo-companions), especially the conversation history in [Final Fantasy Resonance](https://github.com/igawa6/eden-duo-companions#final-fantasy-resonance). See [changes and test coverage](CHANGELOG.md), [X reader notes](tests/x/README.md), [X-2 reader notes](tests/x2/README.md) and [portrait tests](tests/icons/README.md).

The original companion code is licensed under [GNU GPL version 3](LICENSE). The font inputs are distributed under the SIL Open Font License, included for [Barlow Semi Condensed](fonts/barlowsemicondensed/OFL.txt) and [Spectral](fonts/spectral/OFL.txt). The game and its artwork belong to their respective owners. This project contains no game files and has no affiliation with Square Enix or Nintendo.
