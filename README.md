# Spira

A touch companion for **Final Fantasy X / X-2 HD Remaster** on [Peanuts Native](https://github.com/igawa6/peanuts-native) and [Eden Duo](https://github.com/igawa6/eden-duo). Keep the game on the top screen and use the lower screen for party stats, local maps, equipment, recent conversations and a spoiler-friendly journal. X uses a blue-grey menu with a contextual HELP strip. X-2 uses a rose menu and colored battle rows.

**Spira 1.1.0** adds a game-specific Home, maps, equipment, ally status and dialogue bookmarks. [Download the installable ZIP](https://github.com/Borealising/Spira-Companion/releases/download/v1.1.0/0100BC300CB48000-Spira-1.1.0.dsmod.zip) or [read the changelog](CHANGELOG.md). Spira is also available from the [Eden Duo companion catalog](https://github.com/igawa6/eden-duo-companions/releases/tag/final-fantasy-x-x-2-hd-remaster-1.1.0).

## Preview

### In game on AYN Thor

These **Spira 1.1.0** screenshots come from the 1240 × 1080 lower screen of an AYN Thor running Eden Duo 1.4.2. Spira reads portraits, lettering, battle numbers and menu textures from your copy of the game. Select an image to see it at full size.

| X-2 · Home | X · Ally status | X-2 · Battle report |
| :---: | :---: | :---: |
| ![Rikku and Paine with shortcuts to Journey and Dresspheres](https://github.com/user-attachments/assets/9ec5ffab-8973-415b-bdc6-0694366702a6) | ![Tidus’s HP, MP, Overdrive and equipped gear](https://github.com/user-attachments/assets/1231cc60-2278-4416-ad94-e6186ad712d7) | ![Rikku and Paine’s HP and MP changes in battle](https://github.com/user-attachments/assets/c5d24e03-4ced-4748-8578-9cc92a4ffe06) |

### Default appearance without game files

When game artwork is unavailable, Spira uses its own icons, drawn panels and bundled fonts. These older 0.2.0 examples use sample data. The download includes no game files.

| Final Fantasy X · Dialogue | Final Fantasy X-2 · Collections |
| :---: | :---: |
| ![Dialogue history with initials in place of portraits](docs/screenshots/dialogue.png) | ![Outfit checklist with undiscovered names hidden](docs/screenshots/dress.png) |

[Download Spira and view installation instructions](https://github.com/Borealising/Spira-Companion/releases/latest)

## Compatibility

Spira targets the English Switch collection **1.0.0**, title ID `0100BC300CB48000`, on Android arm64 with DSMod runtime 25. It checks both the collection and the loaded game program before reading live data. It was developed on an AYN Thor with a 1240 × 1080 lower display.

[Thor testing for 1.1.0](https://github.com/igawa6/eden-duo-companions/pull/148#issuecomment-8110764708) covered both games through the first battle on Eden Duo 1.4.2 and X on an isolated Peanuts Native build. X-2 on Peanuts Native remains untested for this version. The opening Zanarkand roadway displayed its layout without a player arrow.

## Using the lower screen

**At the collection menu**, choose X or X-2 on the main screen. Once Spira recognizes the game, it automatically opens the matching Home, even if you were browsing the other adventure. You can also tap either game on the lower screen to browse its companion without sending input to the game.

**Home** keeps the selected adventure. Switch between X and X-2 at the upper right. Before loading a save, Home shows journal checkmarks, saved map visit counts and a shortcut to the dialogue setting. Once the party loads, it shows the current location when recognized, portraits, HP, MP, gil and play time. At the start of combat, Home switches to Party. Tap Home during battle to inspect the current fight.

**Transitions** adds a small 150 ms glint to a newly selected bottom tab. Tap the setting on Home to switch it off for both games. Automatic navigation, game changes and actions within a page stay still.

| Page | How to use it |
| --- | --- |
| **Home** | Tap the location to open Map, a portrait for status, or a record to open Journey, primers or dresspheres, battle observations, or saved dialogue. |
| **Party** | See HP, MP, active members and reserves. In combat, HP and MP sit side by side. Each bar shows the latest signed change and the maximum below it. Red means a loss and green means a gain. The number clears after about 2.5 seconds. Tap an ally to inspect their status and both equipment slots. Use the arrows to switch allies or **Party** to return to the formation. |
| **Map** | See the current room when supported. **Region** shows links between visited stops. **World** shows explored regions. **Here** returns to your current location. |
| **Journal** | Choose **Journey** for milestones or pick one of seven collections. Tap a circle to change a manual checkmark. The lower strip reveals the selected entry and its hint in separate steps. |
| **Loadout** | Browse **Items**, inspect **Equipment**, or open **Battle report** to review the current and most recent observed fights. |
| **Dialogue** | Browse the current session with **Earlier**, **Later** and **Latest**. Tap a ribbon beside a line to save it, then open **Saved** to review it. **Auto open** follows new supported subtitles from Home or Party and returns after a pause. During combat the party stays in view. |

Choose **X** or **X-2** at the top to browse that game's notes. Tap **Party** to return to the game in progress.

### Checking an ally

Tap a party member during exploration or battle. Each gauge shows the percentage remaining and how much HP or MP would bring the character back to full. X shows Overdrive, weapon and armor. X-2 shows level, chapter and accessories. Equipment details appear when the game supplies them. If the party changes, Spira follows the selected ally by name and closes the detail page if it can no longer identify them. Automatic conversation pop-ups pause while inspecting an ally.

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

Tap an icon or use the arrows below the map. A fine line joins a crowded icon to its true position. Pinch or press **+** and **−** to zoom from 1× to 4×. Drag at higher magnification and press **Fit** to see the entire map again.

**Local** uses the current game's own floor geometry. Some areas have several possible floors, hidden paths, event-only scenes or no reliable guide. In those cases the panel keeps the **Region** diagram. The routes there show connections between visited rooms. They cannot tell whether a route is open. A facility symbol on that diagram identifies the room that contains it.

### Inspecting gear and battles

1. Open **Loadout → Equipment** and choose a portrait. Joined reserves have their own portraits. The left panel shows the selected character's two worn slots and vitals.
2. In X select a weapon or armor slot to see compatible pieces. In X-2 select either accessory slot. The right panel identifies equipped copies separately, even when two characters wear the same accessory.
3. Switch between **Owned** and **In bag**. Select a piece to read its effects or available slots in the lower strip. These controls only inspect gear. Equip it through the game menu.
4. In **Battle report**, open **Current** or **Latest**. The panel totals observed HP and MP gains and losses for each member. Changes between samples may cancel out. A partial report marks a gap in the observations. Reports stay in memory and clear when the game session changes.

### Spoiler controls

- Clouds cover unseen regions. The map records visited places separately for X and X-2. It starts with this run. **Past visits** asks before showing remembered places because those may come from a different save. **This run** covers them again. Loading an earlier clock clears the current route. If two saves look identical to the reader, visits can carry over during a session.
- Story titles, uncollected entries and directions start hidden. Even a completed story checkpoint stays unnamed. An item that the game confirms you own can show its name.
- Tap a row to select it, then tap **Reveal item name** or **Reveal milestone** at the bottom. Selecting another row covers the previous one. **Reveal list** opens all the names in that list until you leave it or tap **Hide list**. Hints always take a separate tap.
- There are 139 entries for X and 111 for X-2. The two checklists track selected goals separately. X-2’s story percentage comes directly from the game and is independent of the checkmarks.
- Automatic checks follow the current game state. X reads learned language volumes. X-2 reads acquired outfits. Spira stores manual checks and visited rooms on this device. Both can carry across saves. They never change your game or save. The [tracker references](src/tracker/sources.md) contain spoilers.

### Live data and privacy

Spira samples the party about five times per second while visible. The active Local map can refresh positions at 80 ms intervals. It checks only the current field. Coordinates, headings, people and inventory are never stored in the companion flags. It reads the game's current combat records because field stats can remain unchanged until a fight ends. X includes the Overdrive gauge. X-2 shows a role when the reader can identify it. Spira reads available portraits, lettering, battle digits and menu graphics locally from the mounted game. When the source is unavailable, it uses drawn emblems, panels and bundled open fonts. The package contains no game artwork.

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

For an interactive preview, run `python tools/preview.py` after installing the host dependencies and open [the local preview](http://127.0.0.1:8250/). Choose a scene from the sidebar and tap the lower screen. It uses the native renderer and touch layout with example data and default artwork. The preview keeps changes in memory until you stop it with Ctrl+C.

1. Close the running game. Copy `dist/0100BC300CB48000-Spira-1.1.0.dsmod.zip` to the handheld. Keep the archive zipped.
2. In Eden Duo, open the game’s **Addons → Install → Dual screen mod** and select the ZIP. In Peanuts Native, go to **Settings → App → Companions → Import a file**. Pick the archive you built.
3. A local package can run native code. Review the source and trust only a package you recognize. Confirm **I trust this file** and **Install** when prompted.
4. Launch the built collection. The panel follows the game you choose. See [Peanuts' companion guide](https://github.com/igawa6/peanuts-native/blob/dev/peanuts-docs/players/faq/companions.md) for screen placement and removal.

If the panel waits through gameplay, check the game version and program, then close and restart the game. For reports, include the game, package version, general situation and what differed between screens. Keep game data, artwork, dialogue, saves and private logs off the issue tracker.

## Project notes

This independent project takes inspiration from the [Eden Duo companions](https://github.com/igawa6/eden-duo-companions), especially the character selection and conversation history in [Final Fantasy Resonance](https://github.com/igawa6/eden-duo-companions#final-fantasy-resonance). See [changes and test coverage](CHANGELOG.md), [X reader notes](tests/x/README.md), [X-2 reader notes](tests/x2/README.md) [portrait tests](tests/icons/README.md), [equipment notes](tests/loadout/README.md) and [atlas sources](src/atlas/sources.md). The atlas notes contain location spoilers.

The journal symbols are adapted from [Tabler Icons v3.34.1](https://github.com/tabler/tabler-icons/tree/v3.34.1). Their [MIT license](src/ui/Tabler-MIT.md) is included in the installable archive.

The original companion code is licensed under [GNU GPL version 3](LICENSE). The font inputs are distributed under the SIL Open Font License, included for [Barlow Semi Condensed](fonts/barlowsemicondensed/OFL.txt) and [Spectral](fonts/spectral/OFL.txt). The game and its artwork belong to their respective owners. This project contains no game files and has no affiliation with Square Enix or Nintendo.
