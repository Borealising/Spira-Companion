# Spira

Play **Final Fantasy X / X-2 HD Remaster** on the top screen and use touch or a controller to explore maps, party stats, gear and dialogue below.

**[Download Spira 1.3.0](https://github.com/Borealising/Spira-Companion/releases/download/v1.3.0/0100BC300CB48000-Spira-1.3.0.dsmod.zip)** · [Release notes](https://github.com/Borealising/Spira-Companion/releases/tag/v1.3.0) · [Install](#build-and-install) · [Player guide](docs/guide.md) · [Roadmap](#release-roadmap) · [Changelog](CHANGELOG.md)

Both games preview side by side while the collection menu is open. Start X or X-2 on the upper screen and watch its panel expand into Home below. To browse before you play, tap either guide.

**Controller** — Press **− + ZR** together (Select + R2 on a Thor with standard bindings). Release both, then move with the D-pad or left stick. A gold line marks the selected title. Press **A** to open its guide or **B** to return control to the game.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="https://github.com/user-attachments/assets/3fd8f67d-f602-477f-be00-bb2043b792ed">
    <img src="https://github.com/user-attachments/assets/b4b9133b-6776-41dc-b427-df7f02adc82e" width="434" alt="Spira’s split launch menu plays silent scenes from X and X-2 side by side. Each side fades independently into its next scene.">
  </picture>
  <br>
  <strong>Launch menu · <a href="https://github.com/Borealising/Spira-Companion/releases/tag/v1.3.0">Spira 1.3.0</a></strong>
  <br>
  <sub>15-second desktop preview with local game artwork and both handoffs · <a href="https://github.com/user-attachments/assets/3fd8f67d-f602-477f-be00-bb2043b792ed">View AYN Thor screenshot</a></sub>
</p>

| X · Growth | X-2 · Battle | X-2 · Home |
| :---: | :---: | :---: |
| ![Tidus's eight field stats and AP to the next Sphere Level](docs/screenshots/growth-121.png) | ![Rikku and Paine in battle with the field layout and a recent HP change](docs/screenshots/battle-121.png) | ![Rikku and Paine with the Home shortcuts and their dresspheres](docs/screenshots/home-x2-121.png) |

<details>
<summary>More screenshots from the AYN Thor</summary>

| X · Zanarkand | X · Monster Arena | X-2 · Party |
| :---: | :---: | :---: |
| ![Tidus’s heading and nearby markers on the main roadway](docs/screenshots/roadway-121.png) | ![All 13 hunting areas with their names hidden on an early save](docs/screenshots/arena-121.png) | ![Party details in X-2](docs/screenshots/thor-x2.png) |

</details>

<details>
<summary>Default artwork without game files</summary>

Spira reads the title art and silent scenes from your installation. If those files are unavailable, the launcher uses the original scenery below. The tracker examples use sample data.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/screenshots/launch-130-still.webp">
    <img src="docs/screenshots/launch-130-test.webp" width="434" alt="The launch menu shifts diagonally as Final Fantasy X and X-2 take turns expanding into full color.">
  </picture>
  <br>
  <sub>Spira 1.3.0 · Launch menu with default artwork</sub>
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

For a still launch screen, set **Transitions** to **Off** on Home. If Spira keeps waiting during gameplay, check the game version and title ID, then restart the game.

[Build from source or try the desktop preview](docs/build.md) · [Screen placement and removal](https://github.com/igawa6/peanuts-native/blob/dev/peanuts-docs/players/faq/companions.md) · [1.3.0 AYN Thor tests](docs/1.3.0.md#ayn-thor-results)

## What you can track

- **X** — Check Sphere Levels, AP and Overdrive modes. Track Monster Arena captures across 13 areas.
- **X-2** — Review dresspheres, Creature Creator recruits, trap pods and Fiend Arena cups.
- **Both games** — Pin a goal, find routes between visited rooms, compare gear, bookmark subtitles and review your last five battles.

Spira 1.3.0 on Android is read-only. It keeps checks, pins and visited rooms on your device. Dialogue and battle reports last only for the session. Spira uses artwork from your copy when available. The download contains no game files.

## Release roadmap

[1.3.0](https://github.com/Borealising/Spira-Companion/releases/tag/v1.3.0) brought both games to the launch screen. **1.4.0 is in development.** The milestones below describe planned work. Their scope may change as we test on both hosts.

| Version | Focus | What you'll be able to try |
| --- | --- | --- |
| 1.3.1 | Maintenance | Launcher performance, stability fixes and community feedback as needed. |
| **1.4.0** | **Inventory, equipment and controller navigation** | Choose a recovery item and an ally, change weapons or armor in X, and manage both accessory slots in X-2. Navigate the lower screen with a controller. |
| 1.5.0 | Battle commands | Choose an ability and a target, check costs and see the result alongside enemy information. |
| 1.6.0 | Character progression | Plan Sphere Grid routes in X. Track dressphere mastery and Garment Grid paths in X-2. |
| 1.7.0 | Collections and completion | Expand the Monster Arena and Creature Creator trackers with unlocks, tournament progress and spoiler-aware goals. |
| 2.0.0 | Dual-screen gameplay | Carry character and target selections across exploration, equipment and combat, with consistent touch and controller support. |

For 1.4.0, the first test is using a Potion on a wounded ally and seeing both the HP gain and the lower stack count. The game handles the action. Spira should report only changes it can verify. Browsing stays available with game controls off.

Follow [input handling](https://github.com/Borealising/Spira-Companion/issues/1), [items](https://github.com/Borealising/Spira-Companion/issues/3), [equipment](https://github.com/Borealising/Spira-Companion/issues/4), [battle commands](https://github.com/Borealising/Spira-Companion/issues/2) and [controller handoffs](https://github.com/Borealising/Spira-Companion/issues/5).

## Project notes

The [Eden Duo catalog](https://github.com/igawa6/eden-duo-companions#final-fantasy-x-x-2-hd-remaster) reviews releases separately.

When reporting an issue, include the game, Spira version and what differed between screens. Leave out game files, artwork, dialogue, saves and private logs.

This independent project takes inspiration from the [Eden Duo companions](https://github.com/igawa6/eden-duo-companions), especially the character selection and conversation history in [Final Fantasy Resonance](https://github.com/igawa6/eden-duo-companions#final-fantasy-resonance).

<details>
<summary>Technical notes and test coverage</summary>

[X reader notes](tests/x/README.md), [X-2 reader notes](tests/x2/README.md), [portrait tests](tests/icons/README.md), [equipment notes](tests/loadout/README.md) and [atlas sources](src/atlas/sources.md). The atlas notes contain location spoilers.

</details>

The journal symbols are adapted from [Tabler Icons v3.34.1](https://github.com/tabler/tabler-icons/tree/v3.34.1). Their [MIT license](src/ui/Tabler-MIT.md) is included in the installable archive.

The original companion code is licensed under [GNU GPL version 3](LICENSE). The font inputs are distributed under the SIL Open Font License, included for [Barlow Semi Condensed](fonts/barlowsemicondensed/OFL.txt) and [Spectral](fonts/spectral/OFL.txt). The game and its artwork belong to their respective owners. This project contains no game files and has no affiliation with Square Enix or Nintendo.
