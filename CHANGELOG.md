# Changes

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
