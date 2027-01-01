# Changes

## 1.4.0-test.1 (in development)

- Open Items from HP or MP on Status. Review recovery targets and stock, including reserves, KO recovery and the last item in a stack.
- Open a specific gear slot from Status. Compare and replace X weapons and armor or move, swap and remove X-2 accessories.
- Navigate individual controls with the D-pad or left stick. The optional on-screen pad sends one button at a time. Spira checks game readings before reporting a result.
- Use local item, equipment, job and button icons where available. The [desktop preview](docs/build.md#practice-without-a-handheld) has sample actions and a controller rehearsal for both games.
- See the [scope and hardware checks](docs/1.4.0.md). The stable download remains 1.3.0.

## 1.3.0

- Both games play silent previews side by side, hands-free. Each panel cycles through up to six short scenes from your local installation and fades into the next. The two panels prepare frames independently at the original video cadence. Missing video falls back to still art, and missing artwork falls back to Spira’s own scenery.
- Start either game on the upper display. Once Spira detects it loading, its panel expands into Home. Tap a panel at the launcher to browse a guide instead.
- Press **− + ZR** to control the lower screen. Move with the D-pad or left stick, press **A** to select and **B** to return control to the game. Moving focus emphasizes a panel without restarting its video.
- The panels share a shallower diagonal with no center emblem. Use **Home → Transitions** for reduced motion. The [desktop preview](docs/build.md) also supports keyboard navigation and the system motion preference.
- This is a read-only launcher release. The experimental Commands panel remains in [Test 1](https://github.com/Borealising/Spira-Companion/releases/tag/v1.3.0-test.1). See the [Thor results](docs/1.3.0.md#ayn-thor-results).

## 1.3.0-test.1

- The launch screen divides X and X-2 along a diagonal. Focus a side to bring it forward in color. Both guides stay selectable. Choosing a game on the upper screen still opens the matching companion.
- With compatible local data, the selector displays title artwork and crossfades between three silent clips per game. It falls back to stills or original illustrations when media is unavailable. Motion can be turned off.
- Open **Commands** from Home, Party or Loadout with a party loaded. The Android package remains read-only. It sends no game inputs and makes no changes to saves.
- The [desktop preview](https://github.com/Borealising/Spira-Companion/blob/v1.3.0-test.1/docs/1.3.0.md) lets you practise battle actions, item use, equipment changes and party or dressphere changes with sample data. Simulate a missed attack, a changed turn or a controller interruption.
- AYN Thor testing of this build is pending for both games in Eden Duo and Peanuts Native.

## 1.2.1

- The launch menu opens over a sunlit lagoon. The two guides use sun and moon symbols. Picking a game on the upper screen still switches Spira automatically and hides the guide selector.
- Open **Monster Arena** in X's Journal for 102 capture counters, 13 areas and goals of one, five or ten per fiend. Completed area sets also count toward the existing Journal list. Manual checks stay separate.
- Open **Creature Creator** in X-2's Journal for the roster, reserves, trap pods and **Fiend Arena** entry counts. Cup and undiscovered fiend names have a reveal control.
- X-2 uses the same portrait and gauge layout in the field and in combat. Brief signed HP and MP changes sit next to their labels. Returning to the title after Game Over hides the demonstration party.
- The local map follows the controlled character during field scripts. Nearby contacts and save spheres can appear while you walk. Only a current interaction can highlight a conversation target.
- Tap a regular FFX ally on Home or Party, then open **Growth** for available Sphere Levels, current and total AP, and eight field stats. With a valid player table mounted, a gauge shows progress toward the next Sphere Level and the exact AP still needed.
- **Modes** lists each ally's 17 Overdrive modes, how to learn them and the remaining counts. The selected mode appears next to the gauge on Status. The top arrows switch allies. The bottom arrows browse modes.
- The FFX reader uses bytes already sampled for the visible party. X-2 and guests keep their existing Status screen. The new progression views store no game data. Spira sends no game inputs and never writes to saves.
- The interactive preview adds **Growth**, **Modes**, **Monster Arena** and **Creature Creator** shortcuts. See the [Thor results and test coverage](docs/1.2.1.md).

### Also included from 1.2.0 development

- Home puts four shortcuts on the left and the front line on the right in both games. Each row shows a full-height portrait, current and maximum HP and MP, and a gauge under each stat. X shows Overdrive. X-2 shows the current outfit, dressphere and level. Returning from the reserves restores front-line updates on Home.
- X-2 matches Psychic, Festivalist and Mascot portraits to the wearer and uses the regular menu for missing outfits and special dresspheres. X no longer shows masked Rikku for Seymour.
- Launch X or X-2 to open its Home automatically. The guide selector is available only while browsing before launch. A missing party during a load keeps the selected game.
- Only a change of bottom tab lights the selected edge for 150 ms. X opens from the left and X-2 opens from the center. The Transitions setting works in both games.
- X Party pairs violet nameplates with silver stat rows. Party and Battle use the same frameless portraits as X Home, including on reserve pages. Journal hints wrap inside the footer, and Dialogue keeps Earlier, Later and Latest in place.
- Pin one Journal entry per game to Home. Next skips completed entries. Names and hints stay behind their spoiler controls.
- Select a known stop on Region to see the shortest marked route by link count. Next service cycles through known facilities. The selected marker and zoom survive a cancelled Past visits prompt.
- Browse the last five completed battle reports in memory alongside the current fight. Reports summarize sampled HP and MP changes.
- Compare equipment side by side. X shows ability and slot differences. X-2 shows accessory effects and owned copies.
- X-2 reads its dial, globe, clouds, stone command faces and gold pointer directly from the mounted game. The fallback design works without game files.
- The interactive preview adds sample battle history, equipment choices, map routes and a slow view of the native tab effect. See the [design notes and test guide](docs/1.2.0.md).

## 1.1.0

- Tap a party member to check HP and MP deficits, recent battle changes, equipment and abilities. Switch allies with the arrows. Status follows the selected ally across formation changes.
- Bookmark dialogue using the ribbon beside a line. Saved lines stay in memory separately for each game, even after they scroll out of the normal log.
- Home and Party now have separate tabs. Selecting a game on the main screen opens the matching Home automatically. Home links to the map, ally status, Journey, primers or dresspheres, the current or latest battle and saved lines.
- Only a bottom tab change triggers the small 150 ms highlight. The Transitions setting persists across sessions.
- The journal uses 14 vector symbols adapted from Tabler Icons. The MIT notice ships with the module.
- Run `python tools/preview.py` for an interactive local preview with seven sample scenes, including the title, field and battle screens for each adventure.
- The version follows the upstream 1.0.0 test series. This release includes the standalone 0.2.1 work below.

Host tests passed for the two game readers, six tabs, map, gear, dialogue, transitions and Android package. Interactive checks used sample data with both default and locally mounted artwork. [AYN Thor tests](https://github.com/igawa6/eden-duo-companions/pull/148#issuecomment-8110764708) reached the first battle in both games on Eden Duo 1.4.2 and in X on a Peanuts Native test build.

## 0.2.1 (development snapshot)

- The collection has its own Home screen with shortcuts to both journals. Spira switches to the selected game’s Party screen before a save loads. The waiting message has no crest above it.
- Adapted the [Eden Duo maintainers’ program lookup](https://github.com/igawa6/eden-duo-companions/pull/148#issuecomment-8097802370) for the standalone map readers. Spira checks the full program ID, searches up to 512 GiB above the main module and retries the last known location after brief interruptions. Android builds now target API 24.
- Packaged licenses under `dualscreen/` for Eden Duo and marked the native module as required in both manifests.
- Five bottom tabs keep Party and Dialogue. Journal now includes Journey and all seven collections. The existing 250 journal keys stay intact.
- Map opens the current supported room with a facing arrow and tap targets for visible doors, save spheres, interaction partners and identified services. The room follows movement while the floor remains fixed. The overview shows previously visited regions with cloud cover. The route diagram connects visited stops. Pinch, drag, +, − and Fit control only the map.
- Loadout includes item quantities, character portraits, equipped slots and separate views of all owned and spare gear. X filters by wearer and slot. X-2 shows each equipped accessory and its slot separately. The game stays in control of equipment changes.
- Battle report follows the current encounter and keeps the last one in memory. It separates observed HP and MP losses from gains and marks incomplete observations.

### Test scope

The Mac checks cover both readers, field positions, directions, service activation, changes of room or party, spoiler controls, zoomed hit targets, equipment filters, battle transitions, the companion ABI and synthetic menu rendering. Read-only mounted archive checks resolved 146 X and 123 X-2 room variants. The coverage count includes revisits that use the same floor. World and Region are original diagrams. The current room uses a verified guide or walkable surface. Ambiguous floors and event-only areas can stay on Region.

An isolated Peanuts Native run on AYN Thor verified Home, opening the X-2 journal before selecting a game, returning to Home, X’s waiting screen, a copied X save, the Zanarkand overpass outline, zoom and item quantities. The overpass displayed a static map without a live player arrow. Movement tracking on other floors and X-2 maps remain unverified on the device. The earlier performance results below apply to their respective versions.

## 0.2.0

- The X menu adds contextual help, a gold cursor and translucent command highlights. Journey and Collections use the same row styling and selection cues.
- Combat places HP and MP alongside the actor, with separate space for each change and maximum. X shows Overdrive under the name. X-2 uses color bands, a role and a level when available. The field view keeps stacked gauges.
- The renderer uses local menu lettering, backdrops, cursors, digits and available portraits. It waits for the selected game source before looking up portraits. Dialogue highlights the focused speaker and reflows lines to fit the available width.
- The waiting screen centers its message above the two journal shortcuts.

### Test scope

On an AYN Thor with Android 13 and Adreno 740, paired captures compared the upper game display with Spira on the 1240 × 1080 lower display. The test app used a copied save for X and a new game for X-2. Turnip T31 runs preceded the waiting-screen cleanup. The system driver runs used the final layout.

- In X, the panel followed the switch from one field member to two combatants. On Turnip, Tidus went from 520 to 506 HP and Auron from 1,030 to 1,000. On the system driver they reached 505 and 947 HP. The readings matched the battle HUD.
- In X-2, Spira showed Rikku as Thief and Paine as Warrior. Four outfits appeared as owned. On both drivers the panel followed damage and Paine's MP change from 18 to 14 after Power Break.
- Checks included automatic dialogue, the return to combat, history navigation, Auto open, manual checks, paging and separate name and hint reveals.

| Combat sample | Driver | Presented frames | Seconds | Average fps |
| --- | --- | ---: | ---: | ---: |
| X | Turnip T31 | 726 | 24.16 | 30.05 |
| X | Qualcomm system | 611 | 20.33 | 30.05 |
| X-2 | Turnip T31 | 908 | 30.22 | 30.05 |
| X-2 | Qualcomm system | 759 | 25.26 | 30.05 |

These Android SurfaceFlinger samples cover the game surface during short combat intervals. Loading and movie transitions dropped frames. Peanuts also logged its existing shader pool warning. Peak logged process footprints were 4,053 MiB in X and 3,871 MiB in X-2, including the games. Android reported thermal status 0 at the end of each X-2 run. The checks do not cover every save, later party changes, every costume, Al Bhed translation or a full playthrough.

The host suite checks all 250 tracker bindings and both readers. The synthetic gallery covers critical HP, KO, reserves and both waiting screens. A separate build from the source files produced a byte-identical Android package.

## 0.1.0

First version of Spira for the English Switch collection 1.0.0 and Peanuts Native's runtime 25.

- Live party HP and MP follow the current combat records when the field records lag. A short signed change appears beside the affected bar. Role changes, character swaps, different rooms and gaps in sampling clear old changes.
- X shows Overdrive, Defend and KO. X-2 shows known dresspheres, KO, chapter and story percentage where available. Both pages read menu portraits from the local game on the asset worker. Artwork is drawn upright with its original left and right orientation.
- Journey and Collections have 250 entries. Some story milestones, language volumes in X and owned outfits in X-2 update automatically. The remaining checkmarks are manual. Single-entry reveals, separate hints and list controls start covered.
- Dialogue keeps a separate in-memory history for each game. Party can follow conversations and return when the exchange ends. Auto open leaves battles and manual browsing alone.
- The panel has a blue theme for X and a rose theme for X-2. After changing pages, row actions wait for the new display before accepting input.

### Test scope

Host tests use synthetic data for both readers, invalid mappings, combat transitions, the subtitle reader, local texture decoding, all row bindings, hidden information, page transitions and the module interface. Device checks used an isolated Android 13 build on an AYN Thor with the full collection and copied saves.

With Turnip T31 on the Adreno 740, the release package matched five sampled English subtitle pages in X and seven in X-2. The tests compared each page across both screens and checked history navigation. X loaded a copied save, showed Defend and followed both active HP totals. X-2 followed damage in two fights and showed a 4 MP skill cost. Each game's sampled 300-frame combat interval had no dropped frames and a 33.3 ms 99th percentile frame time. Peak logged memory reached 4,046 MiB for X and 3,876 MiB for X-2. These are short runs and include the game itself.

Device coverage focuses on the opening hours. Later party members, creature teams, every costume and status effect, all story branches and other languages remain unverified. The companion can leave out a page or status when it cannot establish reliable data. The trackers cover selected objectives and should not be used as a guarantee of full completion.
