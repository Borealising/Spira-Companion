# Changes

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
