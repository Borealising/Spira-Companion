# Spira player guide

[Install Spira](../README.md#build-and-install) · [Goals](#pinning-a-goal) · [Captures](#tracking-captures) · [Status](#checking-an-ally) · [Dialogue](#saving-lines) · [Maps](#reading-a-map) · [Gear and battles](#inspecting-gear-and-battles) · [Spoilers](#spoiler-controls)

The current stable release is 1.3.0. The sections marked **1.4.0 test** apply to the development build.

## Using the lower screen

At the collection menu, X and X-2 preview automatically. Hold a panel to bring it forward or tap it to browse a guide. Switch guides in the top right. Launch a game on the upper screen and Spira opens its Home as soon as it detects the game loading. Moving the upper menu cursor alone leaves both previews running.

### Using a controller

1. Press **Minus (−) + ZR** together, then release both. On the AYN Thor, try **Select + R2**. If your controls are remapped, use the buttons assigned to Minus and ZR in your host.
2. A gold line marks the selected title. Right or Down moves to the next choice. Left or Up moves back. The left stick works too. Both previews keep playing as you change focus.
3. Press **A** to open the highlighted guide or use a control. Inside a guide, a gold frame moves between the six tabs and then the controls on the page. The order wraps around.
4. Press **B** or **− + ZR** again to give the controller back to the game. This leaves the current guide open. Start the game on the upper screen.

While Spira has the controller, the game keeps running. Use touch for gestures such as dragging or pinching the map and for precise selections within a diagram.

### Pages

| Page | What to try |
| --- | --- |
| **Home** | Tap the location for Map, a portrait for Status or a shortcut for your records. Before loading a save, you can review checks and visits or change dialogue settings. |
| **Party** | Check HP, MP and reserves. X shows Overdrive. X-2 shows levels and dresspheres. Tap an ally for details, then **Party** to return. |
| **Map** | Use **Local** for the room, **Region** for routes, **World** for explored regions and **Here** to return to your location. |
| **Journal** | Choose **Journey** or one of seven collections. Tap a circle to change a manual check. Reveal names and hints separately. |
| **Loadout** | Browse items, compare equipment or review the current battle and five recent fights. |
| **Dialogue** | Read recent subtitles or open **Saved** for bookmarks. |

When battle starts on Home, Spira switches to Party. X shows HP and MP side by side. X-2 keeps its field layout. Red and green numbers show losses and gains for about 2.5 seconds. Tap **Home** to inspect the fight.

Set **Transitions** to **Off** on Home to stop the [launch screen](1.3.0.md) from playing video and to disable the tab highlight animation. The setting applies to both games.

## Pinning a goal

In **Journal**, select a row, then tap **Pin**. Home replaces the Journey shortcut with the category and entry number. Tap it to return to the row. **Next** moves to the next unfinished entry in that list without moving the pin. **Unpin** restores the Journey shortcut. Each adventure has its own pin.

## Tracking captures

Open **Journal** and tap the command in the upper right. Spira reads the loaded game's records. Zero means a verified empty count. A dash means the reading is unavailable.

- **X · Monster Arena** covers 102 fiends across 13 areas. Tap **Goal** to cycle through one, five and ten captures per species. **Here** selects your hunting area where the map supports it. **Next area** skips areas that meet the current goal. Tap an area to see each fiend's count out of ten. **Show names** uncovers the remaining names. The area conquest list also recognizes a full set of first captures while the records are available.
- **X-2 · Creature Creator** shows the eight roster slots, party or reserve status, level, size, field HP and MP, and your supply of trap pods. **Fiend Arena** lists tournament availability and entries, including losses. **Show names** reveals locked cup names. Set traps and enter cups in the game.

## Checking an ally

Tap a party member during exploration or battle. Each gauge shows the percentage remaining and how much HP or MP would bring the character back to full. X shows Overdrive, weapon and armor. X-2 shows level, chapter and accessories. Equipment details appear when the game supplies them. If the party changes, Spira follows the selected ally by name and closes the detail page if it can no longer identify them. Automatic conversation pop-ups pause while inspecting an ally.

In FFX, regular party members have two more views. The top arrows keep the same view open as you switch allies.

- **Growth** shows available Sphere Levels, AP toward the next level, total AP and eight field stats. With the game's player table mounted, **AP to next** counts down and a bar fills. A dash means the target is unavailable. **MAX** means the ally holds 99 levels.
- **Modes** shows the equipped Overdrive mode, the learned total and each mode’s condition. **To learn** counts qualifying events. **Pending** means the count has reached zero and the game has yet to confirm the unlock. Use **Previous** and **Next** for all 17 modes. Change the equipped mode in the game.

## Saving lines

Enable English subtitles in the game. **Dialogue** holds the last 96 cards per game. Use **Earlier** and **Later** to browse. **Auto open** follows subtitles from Home or Party and returns after a pause. It stays off during combat and while you inspect an ally.

Fast skips, hidden screens and unsupported pages can leave gaps. Partially translated Al Bhed in X-2 is unverified.

Tap a ribbon to keep a subtitle, including continuation cards. Tap it again to remove it. **All Lines** returns to your reading position and **Latest** returns to the live log. Each game has room for up to 96 saved cards in memory, separate from its rolling history. Loading a game more than five seconds earlier on the play clock or ending the session clears the bookmarks.

## Reading a map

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

## Using a recovery item · 1.4.0 test

Select the HP or MP area of an ally’s Status page or open **Loadout → Items**. Choose an item and **Use**, then select an eligible ally when prompted. Check the proposed target and stock. **Back** lets you revise the selection.

On Android, **Controls** opens a manual pad. Follow the cursor in the upper game menu and finish the action there. Each virtual button represents one game input. **Stop** closes the pad. A result is shown only after the party and inventory reflect the selection. See [controller help](controller.md) and the [test plan](1.4.0.md).

## Inspecting gear and battles

1. Open **Loadout → Equipment** and choose a portrait. Joined reserves have their own portraits. The left panel shows the selected character's two worn slots and vitals.
2. In X select a weapon or armor slot to see compatible pieces. In X-2 select either accessory slot. The right panel identifies equipped copies separately, even when two characters wear the same accessory.
3. Switch between **Owned** and **In bag**. Select a piece to read its effects or available slots in the lower strip. In 1.3.0 the panel is for inspection. In the **1.4.0 test**, select a compatible piece to review the change and open the controls. You can also open a specific slot from an ally’s Status page.
4. Tap **Compare** when another piece is available. The arrows cycle through alternatives. X shows abilities gained and lost and the change in empty slots. X-2 shows effects, wearers and counts. Tap **Gear list** to return.
5. In **Battle report**, open **Current** or **Latest**. Tap **Older** and **Newer** to browse up to five completed fights. The panel totals observed HP and MP gains and losses for each member. Changes between samples may cancel out. A partial report marks a gap in the observations. Reports stay in memory and clear when the game session changes.

## Spoiler controls

- Clouds cover unseen regions. The map records visited places separately for X and X-2. It starts with this run. **Past visits** asks before showing remembered places because those may come from a different save. **This run** covers them again. Loading an earlier clock clears the current route. If two saves look identical to the reader, visits can carry over during a session.
- Story titles, uncollected entries and directions start hidden. Even a completed story checkpoint stays unnamed. An item that the game confirms you own can show its name.
- Tap a row to select it, then tap **Reveal item name** or **Reveal milestone** at the bottom. Selecting another row covers the previous one. **Reveal list** opens all the names in that list until you leave it or tap **Hide list**. Hints always take a separate tap.
- There are 139 entries for X and 111 for X-2. The two checklists track selected goals separately. X-2’s story percentage comes directly from the game and is independent of the checkmarks.
- Automatic checks follow the current game state. X reads learned language volumes and area capture sets. X-2 reads acquired outfits. Spira stores manual checks, pinned goals and visited rooms on this device. They can carry across saves. They never change your game or save. Creature names, counts and trap supplies stay out of the checkmarks. The [tracker references](../src/tracker/sources.md) contain spoilers.

## Live data and privacy

Spira checks the party about five times a second while visible. In battle it reads combat records because field stats can lag until the fight ends. The Local map can update every 80 ms. Spira stores visited rooms, but never saves coordinates, headings, people or inventory.

Spira reads portraits, lettering, battle numbers and menu artwork from your mounted game. Without those files it uses its own artwork and bundled fonts. Gameplay requires no network access. Spira 1.3.0 sends no game inputs. The **1.4.0 test** can send individual button presses through the controller panel. Neither version writes game memory, saves or transcripts.
