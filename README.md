# Spira

A touch companion for **Final Fantasy X / X-2 HD Remaster** on [Peanuts Native](https://github.com/igawa6/peanuts-native) and [Eden Duo](https://github.com/igawa6/eden-duo). Keep playing on the top screen while you check your party, map, inventory, captures and recent conversations on the lower screen.

**[Download Spira 1.2.1 for Android](https://github.com/Borealising/Spira-Companion/releases/download/v1.2.1/0100BC300CB48000-Spira-1.2.1.dsmod.zip)** · [Install](#build-and-install) · [Changes](CHANGELOG.md) · [Thor test results](docs/1.2.1.md#ayn-thor-results)

This release adds a new launch screen, **Monster Arena** and character progression in X, and **Creature Creator** in X-2. X-2 keeps the same party rows when a fight begins, with damage, healing and MP changes beside the gauges. Both games now have pinned goals, equipment comparisons, routes between known stops and the last five battle reports.

## Preview

### On the AYN Thor with game files

These are 1240 × 1080 lower-screen captures of Spira 1.2.1 on Eden Duo 1.4.2. The launch scene is drawn by Spira. When a game loads, Spira reads portraits, lettering, battle numbers and menu artwork from your copy. Select an image for the full-size version.

| Collection · Launch | X · Growth | X-2 · Battle |
| :---: | :---: | :---: |
| ![The two guides over a sunlit lagoon](docs/screenshots/launch-121.png) | ![Tidus's eight field stats and AP to the next Sphere Level](docs/screenshots/growth-121.png) | ![Rikku and Paine in battle with the field layout and a recent HP change](docs/screenshots/battle-121.png) |

<details>
<summary>More Thor screenshots · X map and Monster Arena, X-2 Home</summary>

| X · Zanarkand | X · Monster Arena | X-2 · Home |
| :---: | :---: | :---: |
| ![Tidus’s heading and nearby markers on the main roadway](docs/screenshots/roadway-121.png) | ![All 13 hunting areas with their names hidden on an early save](docs/screenshots/arena-121.png) | ![Rikku and Paine with the Home shortcuts and their dresspheres](docs/screenshots/home-x2-121.png) |

</details>

### Default appearance without game files

Spira uses its own icons, panels and bundled fonts when artwork is unavailable. These previews use sample readings so you can see a partly completed arena, a roster with recruits and the different types of battle changes. No game files are included in the download.

| X · Monster Arena | X-2 · Creature Creator | X-2 · Battle |
| :---: | :---: | :---: |
| ![Capture progress by area, with undiscovered names covered](docs/screenshots/arena-sample.png) | ![Four reserve creatures and the player's trap pod supply](docs/screenshots/creator-sample.png) | ![Battle rows with damage, healing and MP changes beside original emblems](docs/screenshots/battle-sample.png) |

## Compatibility

Spira targets the English Switch collection **1.0.0**, title ID `0100BC300CB48000`, on Android arm64 with DSMod runtime 25 or later. It checks both the collection and the loaded game program before reading live data. Early-game testing on the AYN Thor covers X and X-2 on both hosts. The [device report](docs/1.2.1.md#ayn-thor-results) distinguishes live results from simulated cases.

Spira 1.2.1 is read-only. Taps change the companion, and game actions stay on the upper screen. Journal checks, pins and visited rooms stay on the device. The [Eden Duo catalog](https://github.com/igawa6/eden-duo-companions#final-fantasy-x-x-2-hd-remaster) publishes its own version after review.

### Planned for 1.3.0

The [1.3.0 milestone](https://github.com/Borealising/Spira-Companion/milestone/1) tracks optional controls for [battle abilities and targets](https://github.com/Borealising/Spira-Companion/issues/2), [Potions, Phoenix Downs and other items](https://github.com/Borealising/Spira-Companion/issues/3) and [equipment changes](https://github.com/Borealising/Spira-Companion/issues/4). The first goals are [keeping the menus in sync](https://github.com/Borealising/Spira-Companion/issues/1) and [handing control back to the player](https://github.com/Borealising/Spira-Companion/issues/5) when the party, turn or input method changes.

## Using the lower screen

**At the collection menu**, tap either guide on the lower screen to browse. You can switch guides in the top right until you launch a game on the main screen. Spira then opens that game’s Home automatically, even if you were reading the other guide. The two buttons disappear and their touch areas turn off. The selection holds through the title screen, loading and battle. Returning to the collection restores browsing.

**Home** puts four shortcuts on the left and stacks party members on the right. Both games show full-height portraits, with initials when a face is unavailable. Each ally has an HP row and an MP row, with the current value, maximum and a thin gauge beneath. X shows Overdrive beside them. X-2 shows level and dressphere, plus chapter and story progress in the header when available. Tap an ally to see Status. Before loading a save, you can check Journal progress, review saved visit counts or change the dialogue setting. When a battle starts from Home, Spira opens Party. Tap Home to inspect the current fight.

**Transitions** briefly lights the edge of the bottom tab you select. X draws a cool line from the left. X-2 lights the bevel from its center. Each lasts 150 ms. Tap **Transitions** on Home or the launch menu to turn it off for both games. Automatic navigation, repeated tabs, shortcuts and actions within a page stay still.

| Page | How to use it |
| --- | --- |
| **Home** | Tap the location to open Map, a portrait for status, or a record to open Journey, primers or dresspheres, battle observations, or saved dialogue. |
| **Party** | See active members and reserves. In battle X puts HP and MP side by side. X-2 keeps its field formation, with HP above MP beside each portrait. A red minus or green plus shows the latest observed change for about 2.5 seconds. Tap an ally for status and equipment. Use the arrows to switch allies or **Party** to return to the formation. |
| **Map** | See the current room when supported. **Region** shows links between visited stops. **World** shows explored regions. **Here** returns to your current location. |
| **Journal** | Choose **Journey** for milestones or pick one of seven collections. Tap a circle to change a manual checkmark. The lower strip reveals the selected entry and its hint in separate steps. |
| **Loadout** | Browse **Items**, inspect **Equipment**, or open **Battle report** to review the current fight and up to five recent fights. |
| **Dialogue** | Browse the current session with **Earlier**, **Later** and **Latest**. Tap a ribbon beside a line to save it, then open **Saved** to review it. **Auto open** follows new supported subtitles from Home or Party and returns after a pause. During combat the party stays in view. |

### Pinning a goal

In **Journal**, select a row, then tap **Pin**. Home replaces the Journey shortcut with the category and entry number. Tap it to return to the row. **Next** moves to the next unfinished entry in that list without moving the pin. **Unpin** restores the Journey shortcut. Each adventure has its own pin.

### Tracking captures

Open **Journal** and tap the command in the upper right. Spira reads the loaded game's records. Zero means a verified empty count. A dash means the reading is unavailable.

- **X · Monster Arena** covers 102 fiends across 13 areas. Tap **Goal** to cycle through one, five and ten captures per species. **Here** selects your hunting area where the map supports it. **Next area** skips areas that meet the current goal. Tap an area to see each fiend's count out of ten. **Show names** uncovers the remaining names. The area conquest list also recognizes a full set of first captures while the records are available.
- **X-2 · Creature Creator** shows the eight roster slots, party or reserve status, level, size, field HP and MP, and your supply of trap pods. **Fiend Arena** lists tournament availability and entries, including losses. **Show names** reveals locked cup names. Set traps and enter cups in the game.

### Checking an ally

Tap a party member during exploration or battle. Each gauge shows the percentage remaining and how much HP or MP would bring the character back to full. X shows Overdrive, weapon and armor. X-2 shows level, chapter and accessories. Equipment details appear when the game supplies them. If the party changes, Spira follows the selected ally by name and closes the detail page if it can no longer identify them. Automatic conversation pop-ups pause while inspecting an ally.

In FFX, regular party members have two more views. The top arrows keep the same view open as you switch allies.

- **Growth** shows available Sphere Levels, AP toward the next level, total AP and eight field stats. With the game's player table mounted, **AP to next** counts down and a bar fills. A dash means the target is unavailable. **MAX** means the ally holds 99 levels.
- **Modes** shows the equipped Overdrive mode, the learned total and each mode’s condition. **To learn** counts qualifying events. **Pending** means the count has reached zero and the game has yet to confirm the unlock. Use **Previous** and **Next** for all 17 modes. Change the equipped mode in the game.

### Saving lines

Tap a ribbon to keep a subtitle, including continuation cards. Tap it again to remove it. **All Lines** returns to your reading position and **Latest** returns to the live log. Each game has room for up to 96 saved cards in memory, separate from its rolling history. Loading a game more than five seconds earlier on the play clock or ending the session clears the bookmarks.

### Reading a map

Open **Map** as you enter a new place. After two matching observations Spira opens **Local** when the room has a verified layout. The gold arrow follows the player and shows the direction they face. The map stays still as the player turns. Some rooms, including the opening Zanarkand overpass, can show the floor outline without a player arrow. Markers can also disappear during loading, battles and scene transitions.

| Symbol | Meaning |
| --- | --- |
| Green door | A visible entrance or exit. A known public facility may appear above its door. |
| Blue person | A character with an enabled interaction. The current interaction target is highlighted in amber. |
| Blue sphere | A save sphere in this room or through the indicated door. |
| Awning or bed | A shop or rest point. A marked entrance describes the facility beyond the door. Inside, the counter must have an enabled interaction. |

Tap an icon or use the arrows below the map. A fine line joins a crowded icon to its true position. A ring marks your selection. A direction arrow appears only when the game provides a usable player position and heading. Pinch or press **+** and **−** to zoom from 1× to 4×. Drag at higher magnification and press **Fit** to see the entire map again. Stepping to a visible stop preserves your zoom. Selecting an off-screen stop fits the map. **Keep hidden** dismisses the Past visits prompt and returns to your selection.

**Local** uses the current game's own floor geometry. Some areas have several possible floors, hidden paths, event-only scenes or no reliable guide. In those cases the panel keeps the **Region** diagram. The routes there show connections between visited rooms. They cannot tell whether a route is open. A facility symbol on that diagram identifies the room that contains it.

On **Region**, tap a known stop or use the arrows. A gold path shows the fewest known links from your position within that region. **Next service** cycles through other known stops with save spheres, shops, inns or transport. It lists connected stops by link count first. Selecting a destination does not move the player.

### Inspecting gear and battles

1. Open **Loadout → Equipment** and choose a portrait. Joined reserves have their own portraits. The left panel shows the selected character's two worn slots and vitals.
2. In X select a weapon or armor slot to see compatible pieces. In X-2 select either accessory slot. The right panel identifies equipped copies separately, even when two characters wear the same accessory.
3. Switch between **Owned** and **In bag**. Select a piece to read its effects or available slots in the lower strip. These controls only inspect gear. Equip it through the game menu.
4. Tap **Compare** when another piece is available. The arrows cycle through alternatives. X shows abilities gained and lost and the change in empty slots. X-2 shows effects, wearers and counts. Tap **Gear list** to return.
5. In **Battle report**, open **Current** or **Latest**. Tap **Older** and **Newer** to browse up to five completed fights. The panel totals observed HP and MP gains and losses for each member. Changes between samples may cancel out. A partial report marks a gap in the observations. Reports stay in memory and clear when the game session changes.

### Spoiler controls

- Clouds cover unseen regions. The map records visited places separately for X and X-2. It starts with this run. **Past visits** asks before showing remembered places because those may come from a different save. **This run** covers them again. Loading an earlier clock clears the current route. If two saves look identical to the reader, visits can carry over during a session.
- Story titles, uncollected entries and directions start hidden. Even a completed story checkpoint stays unnamed. An item that the game confirms you own can show its name.
- Tap a row to select it, then tap **Reveal item name** or **Reveal milestone** at the bottom. Selecting another row covers the previous one. **Reveal list** opens all the names in that list until you leave it or tap **Hide list**. Hints always take a separate tap.
- There are 139 entries for X and 111 for X-2. The two checklists track selected goals separately. X-2’s story percentage comes directly from the game and is independent of the checkmarks.
- Automatic checks follow the current game state. X reads learned language volumes and area capture sets. X-2 reads acquired outfits. Spira stores manual checks, pinned goals and visited rooms on this device. They can carry across saves. They never change your game or save. Creature names, counts and trap supplies stay out of the checkmarks. The [tracker references](src/tracker/sources.md) contain spoilers.

### Live data and privacy

Spira samples the party about five times per second while visible. The active Local map can refresh positions at 80 ms intervals. It checks only the current field. Coordinates, headings, people and inventory are never stored in the companion flags. It reads the game's current combat records because field stats can remain unchanged until a fight ends. X includes the Overdrive gauge. X-2 shows a role when the reader can identify it. Spira reads available portraits, lettering, battle digits and menu graphics locally from the mounted game. When the source is unavailable, it uses drawn emblems, panels and bundled open fonts. When available, X-2’s dial, globe, cloud layer and stone texture come from the player’s mounted menu files. Stacked stone buttons, a gold pointer and a brighter edge mark the selection. The package contains no game artwork.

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

For an interactive preview, run `python tools/preview.py` after installing the host dependencies. Open [Launch menu](http://127.0.0.1:8250/#launch), [X Home](http://127.0.0.1:8250/#x-field), [Growth](http://127.0.0.1:8250/#x-growth), [Modes](http://127.0.0.1:8250/#x-modes) or [X-2 Home](http://127.0.0.1:8250/#x2-field). The sidebar simulates the game on the top screen. **Title** tests automatic selection before a party loads. **Field** loads a sample journey and **Battle** opens a fight. Tap the lower screen to use the native controls. **Slow ×4** and **Still** affect only preview playback.

Open [Monster Arena](http://127.0.0.1:8250/#x-arena) or [Creature Creator](http://127.0.0.1:8250/#x2-creatures) to try the collection controls. [X-2 Battle](http://127.0.0.1:8250/#x2-battle) shows a hit, a heal and an MP cost together. The standalone preview uses the module's renderer and touch layout with invented readings and default artwork. Checkmarks, goals, visits and the Transitions setting stay in memory until you stop the preview. No phone or game installation is needed.

1. Close the running game. Copy `dist/0100BC300CB48000-Spira-1.2.1.dsmod.zip` to the handheld. Keep the archive zipped.
2. In Eden Duo, open the game’s **Addons → Install → Dual screen mod** and select the ZIP. In Peanuts Native, go to **Settings → App → Companions → Import a file**. Pick the archive you built.
3. A local package can run native code. Review the source and trust only a package you recognize. Confirm **I trust this file** and **Install** when prompted.
4. Launch the built collection. The panel follows the game you choose. See [Peanuts' companion guide](https://github.com/igawa6/peanuts-native/blob/dev/peanuts-docs/players/faq/companions.md) for screen placement and removal.

If the panel waits through gameplay, check the game version and program, then close and restart the game. For reports, include the game, package version, general situation and what differed between screens. Keep game data, artwork, dialogue, saves and private logs off the issue tracker.

## Project notes

This independent project takes inspiration from the [Eden Duo companions](https://github.com/igawa6/eden-duo-companions), especially the character selection and conversation history in [Final Fantasy Resonance](https://github.com/igawa6/eden-duo-companions#final-fantasy-resonance). See [changes and test coverage](CHANGELOG.md), [X reader notes](tests/x/README.md), [X-2 reader notes](tests/x2/README.md), [portrait tests](tests/icons/README.md), [equipment notes](tests/loadout/README.md) and [atlas sources](src/atlas/sources.md). The atlas notes contain location spoilers.

The journal symbols are adapted from [Tabler Icons v3.34.1](https://github.com/tabler/tabler-icons/tree/v3.34.1). Their [MIT license](src/ui/Tabler-MIT.md) is included in the installable archive.

The original companion code is licensed under [GNU GPL version 3](LICENSE). The font inputs are distributed under the SIL Open Font License, included for [Barlow Semi Condensed](fonts/barlowsemicondensed/OFL.txt) and [Spectral](fonts/spectral/OFL.txt). The game and its artwork belong to their respective owners. This project contains no game files and has no affiliation with Square Enix or Nintendo.
