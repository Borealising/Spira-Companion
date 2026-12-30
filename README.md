# Spira

Play **Final Fantasy X / X-2 HD Remaster** on the top screen and use the lower touchscreen for maps, party stats, gear and dialogue.

**[Download Spira 1.2.1 for Android](https://github.com/Borealising/Spira-Companion/releases/download/v1.2.1/0100BC300CB48000-Spira-1.2.1.dsmod.zip)** · [Install](#build-and-install) · [Player guide](docs/guide.md) · [Changelog](CHANGELOG.md)

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="https://github.com/user-attachments/assets/060eee57-f603-46b3-9d98-c0929549d8bf">
    <img src="https://github.com/user-attachments/assets/ec5dc712-914d-411f-8beb-552f2b6a29f3" width="434" alt="Spira’s launch menu expands each selection in turn, showing the title art and a scene from Final Fantasy X and X-2.">
  </picture>
  <br>
  <strong>Launch menu · <a href="https://github.com/Borealising/Spira-Companion/releases/tag/v1.3.0-test.1">Spira 1.3.0 Test 1</a></strong>
  <br>
  <sub>Desktop preview with local game artwork and cutscenes · <a href="https://github.com/user-attachments/assets/060eee57-f603-46b3-9d98-c0929549d8bf">View still image</a></sub>
</p>

| 1.2.1 · Launch | X · Growth | X-2 · Battle |
| :---: | :---: | :---: |
| ![The two guides over a sunlit lagoon](docs/screenshots/launch-121.png) | ![Tidus's eight field stats and AP to the next Sphere Level](docs/screenshots/growth-121.png) | ![Rikku and Paine in battle with the field layout and a recent HP change](docs/screenshots/battle-121.png) |

<details>
<summary>More screenshots from the AYN Thor</summary>

| X · Zanarkand | X · Monster Arena | X-2 · Home |
| :---: | :---: | :---: |
| ![Tidus’s heading and nearby markers on the main roadway](docs/screenshots/roadway-121.png) | ![All 13 hunting areas with their names hidden on an early save](docs/screenshots/arena-121.png) | ![Rikku and Paine with the Home shortcuts and their dresspheres](docs/screenshots/home-x2-121.png) |

</details>

<details>
<summary>Default artwork without game files</summary>

Without compatible game files, Spira uses its own artwork. The tracker examples below use sample data.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/screenshots/launch-130-still.webp">
    <img src="docs/screenshots/launch-130-test.webp" width="434" alt="The launch menu shifts diagonally as Final Fantasy X and X-2 take turns expanding into full color.">
  </picture>
  <br>
  <sub>Spira 1.3.0 Test 1 · Launch menu with default artwork</sub>
</p>

| X · Monster Arena | X-2 · Creature Creator | X-2 · Battle |
| :---: | :---: | :---: |
| ![Capture progress by area, with undiscovered names covered](docs/screenshots/arena-sample.png) | ![Four reserve creatures and the player's trap pod supply](docs/screenshots/creator-sample.png) | ![Battle rows with damage, healing and MP changes beside original emblems](docs/screenshots/battle-sample.png) |

</details>

## Build and install

Use [Eden Duo](https://github.com/igawa6/eden-duo) or [Peanuts Native](https://github.com/igawa6/peanuts-native) on Android arm64 with DSMod runtime 25 or later. Spira supports the English Switch collection **1.0.0** (`0100BC300CB48000`).

1. Close the game and save the downloaded ZIP to your handheld. **Keep it zipped.**
2. Select the ZIP in your app.
   - **Eden Duo** — Open the game’s **Addons → Install → Dual screen mod**.
   - **Peanuts Native** — Open **Settings → App → Companions → Import a file**.
3. Local packages can run native code. Only select **I trust this file** and **Install** if you trust the source.
4. Launch the collection and choose X or X-2. Spira opens the matching guide automatically.

If Spira keeps waiting during gameplay, check the game version and title ID, then restart the game.

[Build from source or try the desktop preview](docs/build.md) · [Screen placement and removal](https://github.com/igawa6/peanuts-native/blob/dev/peanuts-docs/players/faq/companions.md) · [AYN Thor test results](docs/1.2.1.md#ayn-thor-results)

## What you can track

- **X** — Check Sphere Levels, AP and Overdrive modes. Track Monster Arena captures across 13 areas.
- **X-2** — Review dresspheres, Creature Creator recruits, trap pods and Fiend Arena cups.
- **Both games** — Pin a goal, find routes between visited rooms, compare gear, bookmark subtitles and review your last five battles.

Spira 1.2.1 is read-only. It keeps checks, pins and visited rooms on your device. Dialogue and battle reports last only for the session. Spira uses artwork from your copy when available. The download contains no game files.

## Project notes

The [1.3.0 roadmap](https://github.com/Borealising/Spira-Companion/milestone/1) covers optional battle, item and equipment controls. The [Eden Duo catalog](https://github.com/igawa6/eden-duo-companions#final-fantasy-x-x-2-hd-remaster) reviews releases separately.

When reporting an issue, include the game, Spira version and what differed between screens. Leave out game files, artwork, dialogue, saves and private logs.

This independent project takes inspiration from the [Eden Duo companions](https://github.com/igawa6/eden-duo-companions), especially the character selection and conversation history in [Final Fantasy Resonance](https://github.com/igawa6/eden-duo-companions#final-fantasy-resonance).

<details>
<summary>Technical notes and test coverage</summary>

[X reader notes](tests/x/README.md), [X-2 reader notes](tests/x2/README.md), [portrait tests](tests/icons/README.md), [equipment notes](tests/loadout/README.md) and [atlas sources](src/atlas/sources.md). The atlas notes contain location spoilers.

</details>

The journal symbols are adapted from [Tabler Icons v3.34.1](https://github.com/tabler/tabler-icons/tree/v3.34.1). Their [MIT license](src/ui/Tabler-MIT.md) is included in the installable archive.

The original companion code is licensed under [GNU GPL version 3](LICENSE). The font inputs are distributed under the SIL Open Font License, included for [Barlow Semi Condensed](fonts/barlowsemicondensed/OFL.txt) and [Spectral](fonts/spectral/OFL.txt). The game and its artwork belong to their respective owners. This project contains no game files and has no affiliation with Square Enix or Nintendo.
