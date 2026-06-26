# GB Rogue 3D — Kanban Board (GBC Target)

**Target:** Game Boy Color. First-person 3D corridor dungeons. Pre-rendered tile maps (Phantasy Star style). Fog of war. "Eyes adjusting to darkness" on rotation.

---

## HOW TO USE

Each `###` block = one card. Pull into **Open** when ready. Move to **In Progress** while working. When every checkbox is ticked AND the acceptance criteria is met, move to **Done**.

Card sizing: **S** = one session. **M** = 2–3 sessions. **L** = 4+ sessions, consider splitting if it feels too big.

---

## PHASE 0 — SCAFFOLD (GBC Toolchain)

---

### CARD 0.1 — Install GBDK-2020 toolchain for GBC

**Acceptance:** Running `lcc -mgbc` from a terminal compiles a `.c` file into a `.gb` ROM that boots in BGB/SameBoy emulator.

- [ ] Install GBDK-2020 ([github.com/gbdk-2020/gbdk-2020/releases](https://github.com/gbdk-2020/gbdk-2020/releases))
- [ ] Add `gbdk/bin` to your PATH
- [ ] In a terminal: `lcc` — confirm it runs (prints usage)
- [ ] `png2asset` — confirm it runs
- [ ] Install BGB emulator ([bgb.bircd.org](http://bgb.bircd.org/)) — best debugger for GBC
- [ ] Open any GBC ROM in BGB to confirm emulator works

**Size: S**

---

### CARD 0.2 — Set up Makefile

**Acceptance:** `make build` produces a `.gb` ROM. `make run` launches it in the emulator. `make clean` deletes build artifacts.

- [ ] Create project directory: `gbrogue/`
- [ ] Create subdirectories: `gbrogue/src/`, `gbrogue/assets/`, `gbrogue/tools/`
- [ ] Write Makefile with these targets:
  - [ ] `build` — compile all `.c` → `.o`, link → `gbrogue.gb`
  - [ ] `run` — launch emulator with ROM
  - [ ] `clean` — delete `.o`, `.gb`, generated asset files
- [ ] Define `GBDK_HOME` variable pointing to your GBDK install
- [ ] Add `-mgbc` to compile flags (targets Game Boy Color)
- [ ] Set MBC5 + SRAM flags in link step

**Size: S**

---

### CARD 0.3 — Minimal "hello world" ROM on GBC

**Acceptance:** A `.gb` ROM that boots in BGB, shows "GB ROGUE" on screen using GBC color mode.

- [ ] Create `src/main.c` with `main()` function
- [ ] Include `<gb/gb.h>`
- [ ] Call `DISPLAY_ON` at startup
- [ ] Set a background color palette with `set_bkg_palette()`
- [ ] Print "GB ROGUE" to screen using `gotoxy()` + text tiles or `printf()`
- [ ] Infinite loop at end so screen persists
- [ ] Compile with `make build` → confirm `gbrogue.gb` is produced
- [ ] Open in BGB → confirm text visible in color mode
- [ ] Enable GBC double-speed mode in BGB and verify ROM still works at 8 MHz

**Size: S**

---

### CARD 0.4 — Single pre-rendered corridor view on screen

**Acceptance:** A ROM that displays ONE pre-rendered corridor view as background tiles. (This proves your asset pipeline works before you render all 360 views.)

- [ ] In Blender/Aseprite/script: render ONE corridor view (straight corridor, facing north, no enemies)
  - [ ] 160×144 pixels
  - [ ] Export as indexed PNG (4 colors max per 8×8 tile for GBC)
- [ ] Run `png2asset` on the PNG:
  - [ ] Produces `.c` file (tile data)
  - [ ] Produces `.h` file (tile indices, map data)
  - [ ] Produces `.map` file (tile map)
- [ ] In `main.c`: `#include` the generated header
- [ ] Load tile data into VRAM: `set_bkg_data(0, tile_count, tile_data)`
- [ ] Load tile map into VRAM: `set_bkg_tiles(0, 0, 20, 18, tile_map)`
- [ ] Set a color palette that looks correct
- [ ] Compile, run, confirm the corridor renders correctly in BGB

**Size: S**

---

## PHASE 1 — 3D RENDERER (The Core Engine)

---

### CARD 1.1 — Define the 2D map grid and scan-forward

**Acceptance:** A 2D grid exists in RAM. `scan_forward(x, y, dir)` walks the grid and returns what corridor shape the player is looking at, and how far ahead the next feature is.

- [ ] Define `MapCell` struct: `u8 type`, `u8 visible`, `u8 explored`
- [ ] Define tile types: `TILE_WALL`, `TILE_FLOOR`, `TILE_DOOR`, `TILE_STAIRS_UP`, `TILE_STAIRS_DOWN`
- [ ] Define `MAP_W` and `MAP_H` (recommend 30×22)
- [ ] Define global `MapCell map[MAP_H][MAP_W]`
- [ ] Write `map_init()` to fill map with walls
- [ ] Write `scan_forward(x, y, direction)`:
  - [ ] Returns corridor type: `VIEW_STRAIGHT`, `VIEW_DEAD_END`, `VIEW_TURN_LEFT`, `VIEW_TURN_RIGHT`, `VIEW_T_JUNCTION`, `VIEW_CROSS`
  - [ ] Returns distance to next feature (1–5)
  - [ ] Only checks tiles flagged as `explored` (fog of war)
- [ ] Write a test: manually carve a corridor, call `scan_forward()`, verify it reads correctly
- [ ] Compile — no errors

**Size: M**

---

### CARD 1.2 — Dungeon generation (corridors only)

**Acceptance:** `map_generate()` produces a dungeon of interconnected corridors. No open rooms. Corridors are 1 tile wide. Dead ends, turns, T-junctions, and 4-way intersections occur.

- [ ] Write room/corridor placement algorithm:
  - [ ] Place nodes on the grid (6–9 "rooms" are now just junction points)
  - [ ] Connect nodes with 1-wide corridors (L-shaped connections)
  - [ ] Mark all corridor tiles as `TILE_FLOOR`
  - [ ] Add dead ends branching off some corridors
- [ ] Place stairs up at player start position
- [ ] Place stairs down at a distant reachable tile (farthest from start)
- [ ] Write debug dump: print the 2D map as ASCII to the terminal / BGB debug output
- [ ] Generate 10 maps in a row — verify no isolated regions, all stairs reachable via BFS check
- [ ] Compile, run — see ASCII map in debug output

**Size: L**

---

### CARD 1.3 — Pre-rendered view lookup table

**Acceptance:** A ROM table indexed by [corridor_type][direction][depth] returns the tile map index to load. A placeholder set of tile maps exists.

- [ ] Define enum for 6 corridor types × 4 directions × 5 depth variants = 120 base views
- [ ] Define enum for interpolation frames: `INTERP_0`, `INTERP_1`, `INTERP_2` (3 frames per transition)
- [ ] Define `VIEW_LOOKUP[corridor_type][direction][depth]` as a 2D array in ROM
- [ ] Initially, point all entries to your single placeholder tile map from Card 0.4
- [ ] Write `get_view_index(type, dir, depth)` that returns the tile map index
- [ ] Write `load_view(index)` that DMAs the tile map to VRAM
- [ ] Compile, run — screen always shows placeholder corridor (since all entries point to it)
- **Note:** You fill in actual tile maps in Card 1.5

**Size: M**

---

### CARD 1.4 — Viewport rendering: connect scan-forward to tile map loading

**Acceptance:** Moving one tile forward loads the correct corridor view. Turning loads the correct rotated view. The world feels consistent.

- [ ] Define player position on the 2D grid: `player.x`, `player.y`, `player.facing` (0=N, 1=E, 2=S, 3=W)
- [ ] Write `render_view()`:
  - [ ] Call `scan_forward(player.x, player.y, player.facing)` → get corridor type and depth
  - [ ] Call `get_view_index(type, facing, depth)` → get tile map index
  - [ ] Call `load_view(index)` → DMA tile map to VRAM
- [ ] On D-pad UP press: step forward one tile, call `render_view()`
- [ ] On D-pad LEFT/RIGHT press: rotate 90°, call `render_view()`
- [ ] Clamp player position so they never walk into walls
- [ ] Test: walk forward through a corridor — same view repeated (since all placeholder). Rotate — same view.
- [ ] Test: walk into a wall — blocked. Rotate at a dead end — blocked.

**Size: M**

---

### CARD 1.5 — Pre-render ALL corridor tile maps

**Acceptance:** 360 pre-rendered corridor views exist as tile maps in ROM. Walking and turning shows correct, varied corridor geometry.

- [ ] Build a rendering script (Blender Python / Aseprite CLI / your tool of choice)
- [ ] For each of the 6 corridor types:
  - [ ] Render at 4 facing directions
  - [ ] Render at 5 feature-depths (feature 1 tile away, 2 tiles away, ... 5 tiles away)
  - [ ] Render 3 interpolation frames per depth transition
  - [ ] Total: 6 × 4 × 5 × 3 = 360 frames
- [ ] Export each frame as a 160×144 indexed PNG
- [ ] Run ALL through `png2asset` — batch them in your Makefile or a shell script
- [ ] Generate one combined `.c`/`.h` with all tile data and tile maps
- [ ] Fill in `VIEW_LOOKUP` table with actual tile map indices
- [ ] Compile. ROM size should be ~127 KB for tile maps + ~2 KB for tiles. Verify it fits.
- [ ] Run in emulator: walk forward — corridor approaches. Rotate — new corridor appears. Different shapes visible.
- [ ] **Note:** Without interpolation yet, movement will snap. That's expected. See Card 1.6.

**Size: L (asset pipeline — most of the work is on PC, not Game Boy code)**

---

### CARD 1.6 — Interpolation between views

**Acceptance:** Forward movement and rotation animate smoothly using pre-rendered in-between frames. No snapping.

- [ ] On forward step: load interp frame 1 → wait 6 frames → load interp frame 2 → wait 6 frames → load final view
- [ ] Use GBC VRAM banks:
  - [ ] Bank 0: currently displayed view
  - [ ] Bank 1: preload next frame via HDMA during vblank
  - [ ] Swap banks → instant transition
- [ ] On rotation: load interp frame 1 (30°) → wait 6 frames → interp frame 2 (60°) → wait 6 frames → final (90°)
- [ ] Test: walk forward — smooth step. Turn left — smooth 90° rotation. Feels like motion, not slideshow.
- [ ] Tune frame delays: too fast = blurry, too slow = sluggish

**Size: M**

---

### CARD 1.7 — Rotation fog (eyes adjusting to darkness)

**Acceptance:** When the player rotates, the new view starts completely fogged and fades to normal fog-of-war over ~300ms. Enemies revealed feel like they materialize from darkness.

- [ ] Define `rotation_fog_timer` counter
- [ ] On rotation: set `rotation_fog_timer = 20` (frames)
- [ ] During timer: new direction's tiles use a dimmed palette (or overlay dark tiles)
- [ ] Each frame: decrement timer. As timer approaches 0, fog lifts.
- [ ] At timer 0: apply normal fog-of-war rules (only explored tiles visible, distant tiles dimmed)
- [ ] Test: walk up to a corner, rotate into a corridor with a monster. First frame = pitch black. Over ~300ms, the corridor and enemy fade into view.
- [ ] **Note:** Card 3.4 handles enemy placement. This card handles the visual fog transition.

**Size: M**

---

## PHASE 2 — PLAYER

---

### CARD 2.1 — Player struct and stats

**Acceptance:** Player stats exist and are initialized. HUD displays them.

- [ ] Define `Player` struct: `x, y, facing, depth, gold, hp, max_hp, str, armor_class, exp, player_level`
- [ ] Create global `Player player`
- [ ] Write `player_init()`: HP 16, STR 16, AC 10, gold 0, depth 1, facing NORTH
- [ ] Reserve bottom 16 pixels of screen for HUD (tile rows 8–9 in the tile map)
- [ ] Draw HUD over the rendered corridor view (redraw both HUD rows each turn)
- [ ] HUD format: `HP:12/16 Str:16 Au:0 D:1`
- [ ] Only redraw HUD portion when values change
- [ ] Test: values display, update on change, no flicker

**Size: S**

---

### CARD 2.2 — Input handling with hold-repeat

**Acceptance:** D-pad moves/rotates smoothly. Hold-forward walks continuously with a short initial delay then fast repeat.

- [ ] Read joypad input each frame with `joypad()`
- [ ] UP: step forward one tile
- [ ] DOWN: step backward (180° turn + step? or just backstep? — decide)
  - [ ] Simpler option: DOWN = 180° turn. No backstep. Classic dungeon crawler convention.
- [ ] LEFT: rotate 90° counter-clockwise
- [ ] RIGHT: rotate 90° clockwise
- [ ] Hold-repeat logic:
  - [ ] First press: action immediately, cooldown = 18 frames
  - [ ] While held and cooldown reaches 0: action + cooldown = 6 frames
  - [ ] On release: reset cooldown
- [ ] Each forward step = one game turn (process monsters, hunger, etc.)
- [ ] Each rotation = no game turn passes (monsters don't move while you spin)
- [ ] Test: hold forward down a long corridor — smooth movement. Hold right — continuous spinning.

**Size: M**

---

### CARD 2.3 — Collision and bump-to-attack

**Acceptance:** Walking into a wall blocks movement. Walking into an enemy tile triggers an attack. Messages display.

- [ ] On forward step: check destination tile type
  - [ ] `TILE_WALL` → block movement, optional "thud" message
  - [ ] `TILE_FLOOR` / stairs → move
  - [ ] Tile occupied by monster → call `combat_player_attack(monster)` instead of moving
- [ ] Write placeholder combat: "You hit the bat." Reduce monster HP by 1. If HP ≤ 0, remove.
- [ ] Fight messages appear in a message area (top 16 pixels, or overlay)
- [ ] Test: bump-attack a manually placed enemy. Messages appear. Enemy dies.

**Size: M**

---

### CARD 2.4 — Message system

**Acceptance:** A message area at the top of the screen shows recent events. Player can cycle through backlog with A button.

- [ ] Reserve top 16 pixels for message area (tile rows 0–1)
- [ ] Define message queue: circular buffer of 8 strings
- [ ] `message_add(const char *msg)`: push to queue, update display
- [ ] Clear message area between turns
- [ ] If more than 2 messages queued in one turn: show newest, allow A to cycle
- [ ] Test: bump-attack monster, see messages appear

**Size: M**

---

## PHASE 3 — MONSTERS & ENEMIES

---

### CARD 3.1 — Monster struct and ROM table

**Acceptance:** Monster types are defined with stats. Enemy instances can be placed on the 2D grid.

- [ ] Define `Monster` struct: `type, x, y, hp, max_hp, asleep_flag, active_flag`
- [ ] Define `MonsterDef` ROM struct: `name, hp, ac, damage_dice, damage_sides, xp, min_depth, max_depth`
- [ ] Create `const MonsterDef monster_table[]` with 5 entries:
  - Bat: HP 2, AC 7, 1d2 damage, XP 1, depth 1–3
  - Snake: HP 4, AC 6, 1d3 damage, XP 3, depth 1–5
  - Hobgoblin: HP 8, AC 5, 1d6 damage, XP 6, depth 3–8
  - Centaur: HP 15, AC 4, 1d8 damage, XP 12, depth 5–12
  - Dragon: HP 55, AC 2, 1d12 damage, XP 100, depth 10+
- [ ] Define `Monster monsters[MAX_MONSTERS]` array (start with 15 slots)
- [ ] Write `monster_spawn(type, x, y)` to activate one from the pool
- [ ] Compile

**Size: S**

---

### CARD 3.2 — Enemy sprite assets (pre-scaled distances)

**Acceptance:** Each monster type has sprite frames at 4 distances. Sprites load into VRAM. A test places one sprite at each distance on screen.

- [ ] For each of 5 monster types, create sprite sheet with:
  - [ ] Distance 1 (adjacent): ~48px tall (3 stacked hardware sprites)
  - [ ] Distance 2: ~28px tall (2 stacked sprites)
  - [ ] Distance 3: ~16px tall (1 sprite)
  - [ ] Distance 4 (fog edge): ~8px tall (1 sprite, dark palette)
- [ ] Export each distance as a GBC-compatible sprite sheet (indexed PNG, max 3 colors + transparent per sprite)
- [ ] Run `png2asset` with sprite mode: `-sw 8 -sh 16` (8×16 hardware sprites)
- [ ] Load sprite data into VRAM with `set_sprite_data()`
- [ ] Write `place_enemy_sprite(type, distance, screen_x)`:
  - [ ] Distance 1 → sets 3 stacked sprites at screen Y = 96
  - [ ] Distance 2 → sets 2 stacked sprites at screen Y = 72
  - [ ] Distance 3 → sets 1 sprite at screen Y = 56
  - [ ] Distance 4 → sets 1 sprite at screen Y = 48, dark palette
- [ ] Test: place a bat at distance 1, then distance 3. Verify size and position look correct against corridor background.

**Size: L (asset work)**

---

### CARD 3.3 — Placing enemies on the map and rendering them

**Acceptance:** Monsters spawn on the 2D grid on level generation. When the player faces a corridor containing a monster, the monster sprite appears at the correct distance and screen position.

- [ ] On `map_generate()`: call `monster_populate_level()`
  - [ ] For each dead-end corridor or junction point: 30–60% chance to spawn 1 monster
  - [ ] Pick random type allowed at current depth
  - [ ] Place at a floor tile at least 3 tiles from player start
- [ ] Write `find_enemies_in_view(player.x, player.y, facing)`:
  - [ ] Scan forward on the grid (reuse scan logic from scan_forward)
  - [ ] For each tile, check if monster present
  - [ ] Return distance to nearest enemy (1–4)
- [ ] In `render_view()`: after loading corridor tile map, call `find_enemies_in_view()`
  - [ ] If enemy found: `place_enemy_sprite(type, distance, 80)` (centered)
  - [ ] If no enemy: clear enemy sprites
- [ ] Test: walk through dungeon, enemies appear in corridors ahead. Walk past them — they disappear from view (behind you). Turn around — they reappear.

**Size: M**

---

### CARD 3.4 — Enemy fog-of-war palette fade

**Acceptance:** Enemies at the edge of fog appear dimmed and dark. As the player approaches (or fog fades after rotation), enemies brighten into full visibility.

- [ ] Define 4 GBC sprite palettes for enemy visibility:
  - [ ] Palette 0: full brightness (distance 1)
  - [ ] Palette 1: 75% brightness (distance 2)
  - [ ] Palette 2: 50% brightness (distance 3)
  - [ ] Palette 3: 25% brightness (distance 4, silhouette)
- [ ] When placing enemy sprite at distance D: assign `set_sprite_prop(sprite_id, PALETTE_D)`
- [ ] On rotation fog (Card 1.7): during fog transition, palette 3 is applied to ALL enemies in view regardless of distance. As timer expires, restore distance-based palettes.
- [ ] Test: enemy at distance 4 is a dark shape. Step forward → distance 3 → sprite size increases + palette brightens. Feels like it materialized.
- [ ] Test: rotate into an enemy — rotation fog starts → enemy is invisible (palette 3 + fog darkens view) → fog lifts → enemy fades in at correct distance-based visibility.

**Size: M**

---

### CARD 3.5 — Monster turn processing and AI

**Acceptance:** After the player acts, monsters take one action. They chase, attack, or idle.

- [ ] Write `monsters_take_turn()` — called once per game turn
- [ ] Loop through all active monsters:
  - [ ] If asleep and player within 6 tiles: wake up
  - [ ] If awake and adjacent to player: attack
  - [ ] If awake but not adjacent: move one step toward player (greedy pathfinding on 2D grid)
  - [ ] Blocked by wall or other monster: don't move
- [ ] Monsters CAN be behind the player (adjacent but not in view). Audio cue: "You hear something breathing..."
- [ ] Monster attacks player: process in `combat_monster_attacks()` (see Card 3.6)
- [ ] Test: place monster ahead, walk toward it. It approaches. Walk past it, turn around. It's there (or was chasing you).

**Size: L**

---

### CARD 3.6 — Full combat system

**Acceptance:** Dice-roll to-hit and damage. Messages report hits, misses, damage, kills, and player death.

- [ ] Write `attack_roll(attacker_str, attacker_bonus, defender_ac)`: d20 + str_bonus + weapon_bonus >= AC → hit
- [ ] Write `damage_roll(dice, sides)`: random damage in range
- [ ] `combat_player_attacks(monster)`:
  - [ ] Roll to-hit. If hit: roll damage, reduce monster HP, message "You hit the bat."
  - [ ] If miss: "You miss the bat."
  - [ ] If monster HP ≤ 0: kill, award XP, message "The bat dies."
- [ ] `combat_monster_attacks(monster)`:
  - [ ] Roll to-hit (monster stats from table). If hit: roll monster damage, reduce player HP, message.
  - [ ] On player HP ≤ 0: trigger `game_over()`
- [ ] Test: fight a bat — see varied damage numbers, misses happen, bat dies, player survives or dies.

**Size: L**

---

### CARD 3.7 — XP and leveling

**Acceptance:** Killing monsters grants XP. Enough XP levels up the player.

- [ ] Award `monster_def.xp` to `player.exp` on kill
- [ ] Define XP thresholds: level 2 at 10, 3 at 30, 4 at 70, 5 at 140...
- [ ] On level-up:
  - [ ] `max_hp += damage_roll(1, 10)`
  - [ ] Restore HP to full
  - [ ] Every other level: `player.str += 1`
  - [ ] Message: "Welcome to level X."
- [ ] Test: kill bats until level-up triggers. Verify HP and STR increase.

**Size: M**

---

## PHASE 4 — ITEMS

---

### CARD 4.1 — Item structs and ROM table

**Acceptance:** Ground item structs and inventory slots exist. ROM table defines 6+ item types.

- [ ] Define `GroundItem` struct: `type, sub_type, x, y, count, modifier`
- [ ] Define `InventorySlot` struct: `type, sub_type, count, modifier, equipped`
- [ ] Define arrays: `ground_items[30]`, `inventory[20]`
- [ ] Define `const ItemDef item_table[]` in ROM:
  - Potion of Healing (restore 2d4 HP)
  - Potion of Strength (+1 STR permanent)
  - Scroll of Identify (reveal item type)
  - Scroll of Enchant Weapon (+1 to-hit & damage)
  - Rations (food, resets hunger)
  - Gold pieces (score)
- [ ] Each entry: name string, tile ID (for ground sprite), category, effect, value

**Size: S**

---

### CARD 4.2 — Item placement on level generation

**Acceptance:** Items appear in corridors alongside monsters. Gold is more common than potions/scrolls.

- [ ] Write `item_populate_level()`:
  - [ ] Place 0–2 items at random floor tiles (not on top of monsters)
  - [ ] Weight: 40% gold, 20% potion, 20% scroll, 15% food, 5% weapon/armor
- [ ] Items rendered as sprites placed at ground level on screen
  - [ ] If item is in current view corridor: place sprite at correct distance
  - [ ] Item sprites: simple glowing orb or bag (8×16 sprite per item type)
- [ ] Test: walk dungeon, see item sprites on the ground ahead

**Size: M**

---

### CARD 4.3 — Pickup and inventory screen

**Acceptance:** Walking onto an item picks it up. SELECT opens inventory with item list.

- [ ] On player move onto tile with ground item: call `item_pickup(index)`
  - [ ] Find empty inventory slot (or stack if same type)
  - [ ] Message: "You picked up a potion."
  - [ ] Remove ground item, clear its sprite
- [ ] On SELECT press: open inventory overlay
  - [ ] Draw inventory as a full-screen overlay (black background, item list)
  - [ ] Navigate with UP/DOWN, select with A, cancel with B
- [ ] Test: walk over items, open inventory, see items listed

**Size: M**

---

### CARD 4.4 — Inventory actions (use, equip, drop)

**Acceptance:** From inventory, player can use potions/scrolls, equip weapons/armor, and drop items.

- [ ] On selecting an item: show action menu ("Use", "Drop", "Cancel")
- [ ] **Use potion:** apply effect, consume 1 count
  - [ ] Healing: `player.hp += d(2,4)`, clamp to max
  - [ ] Strength: `player.str += 1`
- [ ] **Read scroll:** apply effect, consume
  - [ ] Identify: prompt to pick another item, reveal its type text
  - [ ] Enchant weapon: +1 to-hit and damage on wielded weapon
- [ ] **Eat rations:** reset hunger counter (see Card 5.4)
- [ ] **Drop:** remove from inventory, place on current tile as ground item
- [ ] Queue messages for all actions
- [ ] Test: use every item type. Effects work. Counts decrement. Messages display.

**Size: L**

---

### CARD 4.5 — Weapons and armor

**Acceptance:** Player can equip weapons and armor. Equipped items modify combat stats.

- [ ] Add weapons to item table: Mace (1d4), Longsword (1d8), Two-handed sword (3d6)
- [ ] Add armor to item table: Leather (AC 8), Chain mail (AC 6), Plate mail (AC 3)
- [ ] Inventory action "Wield" sets `player.weapon_index`
- [ ] Inventory action "Wear" sets `player.armor_index`
- [ ] Equipped items marked with `*` in inventory
- [ ] Combat uses weapon damage dice and armor AC
- [ ] "Take off" unequips
- [ ] Test: equip longsword — higher damage rolls. Equip plate mail — monsters miss more often.

**Size: L**

---

### CARD 4.6 — Cursed items (optional, cut for MVP if needed)

**Acceptance:** Some weapons/armor are cursed and cannot be unequipped without Remove Curse.

- [ ] Add `ITEM_FLAG_CURSED` bit
- [ ] 10% chance cursed on generation
- [ ] On equip if cursed: message "You feel a dark presence..." — cannot unequip
- [ ] Scroll of Remove Curse: clears curse on both weapon and armor
- [ ] Test: equip cursed sword, try to remove (fails), use Remove Curse scroll, unequip works

**Size: M**

---

## PHASE 5 — GAME LOOP

---

### CARD 5.1 — Stair traversal

**Acceptance:** Walking onto stairs descends to next depth or ascends. Each transition generates a new map.

- [ ] Detect when player steps onto `TILE_STAIRS_DOWN`: call `level_descend()`
- [ ] `level_descend()`: `player.depth++`, generate new map, place player on stairs-up
- [ ] Detect `TILE_STAIRS_UP`: call `level_ascend()`
- [ ] Message: "You descend to depth X."
- [ ] Test: descend stairs → new level with harder monsters. Go back up.

**Size: M**

---

### CARD 5.2 — Amulet of Yendor and win condition

**Acceptance:** Amulet at depth 10. Retrieve it, ascend to depth 1, exit = win.

- [ ] At depth 10: place Amulet in a far corridor dead-end
- [ ] Amulet has unique sprite (glowing bright, different from normal items)
- [ ] On pickup: "You have found the Amulet of Yendor!"
- [ ] If player on depth 1 WITH Amulet and steps on stairs-up: `game_win()`
- [ ] Win screen: victory text, stats, prompt to restart
- [ ] Test: full run — descend to 10, grab Amulet, ascend to 1, exit, win

**Size: M**

---

### CARD 5.3 — Death and game over

**Acceptance:** HP reaches 0 → death screen with stats. Restart works.

- [ ] After combat: check `player.hp <= 0`
- [ ] Call `game_over()`:
  - [ ] Fill screen black
  - [ ] Display tombstone or skull graphic
  - [ ] Show stats: gold, deepest depth, monsters killed
  - [ ] "Press START to try again."
- [ ] On START: reinitialize all game state, show title screen
- [ ] Test: let a monster kill you. Death screen. Restart. Clean state.

**Size: M**

---

### CARD 5.4 — Hunger system

**Acceptance:** Hunger counter decreases. At 0, HP drains. Food resets it.

- [ ] Add `player.hunger` field, start at ~1000
- [ ] Decrement 1 per game turn
- [ ] At 200: message "You are getting hungry."
- [ ] At 0: message "You are starving!" — lose 1 HP every ~15 turns
- [ ] Eating rations: reset to ~800
- [ ] Test: walk a lot without eating — hunger messages, then damage, then death

**Size: S**

---

## PHASE 6 — POLISH

---

### CARD 6.1 — Title screen

**Acceptance:** Title screen appears on boot. START begins game.

- [ ] Create title screen tile map (pre-rendered or hand-drawn): "GB ROGUE" title + dungeon background
- [ ] Display "Press START" blinking at bottom
- [ ] On START: fade to black, generate first level, begin game
- [ ] Test: boot ROM → title → START → first dungeon appears

**Size: M**

---

### CARD 6.2 — Visual hit feedback

**Acceptance:** When player or enemy is hit, the screen flashes briefly.

- [ ] On player hit: swap to a "damage" palette for 8 frames — red tint on background
- [ ] On enemy hit: briefly swap enemy sprite palette to white for 8 frames
- [ ] Test: fight a monster — see hit flashes

**Size: S**

---

### CARD 6.3 — Save system decision

**Acceptance:** A save method is chosen and implemented. (Or no-save is a valid choice.)

- [ ] **Choose one:**
  - [ ] **Option A — No saves:** simplest, ship faster. Single-session roguelike.
  - [ ] **Option B — SRAM save:** use MBC5 SRAM. Save player stats, depth, inventory on "Save and Quit." Load on boot.
- [ ] If SRAM: implement `save_game()` / `load_game()` using `SWITCH_RAM_BANK()` and SRAM writes
- [ ] If no-save: nothing to implement. Document the decision.
- [ ] Test save/load if implemented: save, close emulator, reopen, load, resume at same depth with same stats.

**Size: S (no-save) / M (SRAM implementation)**

---

### CARD 6.4 — Sound effect stubs

**Acceptance:** Code calls `sfx_play(SFX_ID)` at key moments. Stub is silent or a simple beep. You can swap in real audio later.

- [ ] Define SFX enum: `SFX_STEP, SFX_ATTACK, SFX_HIT, SFX_PICKUP, SFX_STAIRS, SFX_DEATH, SFX_LEVELUP, SFX_THUD`
- [ ] Write `sfx_play(u8 id)` — no-op initially
- [ ] Insert calls:
  - Forward step: `SFX_STEP`
  - Player attacks: `SFX_ATTACK`
  - Player hit: `SFX_HIT`
  - Pickup item: `SFX_PICKUP`
  - Stairs: `SFX_STAIRS`
  - Player death: `SFX_DEATH`
  - Level up: `SFX_LEVELUP`
  - Walk into wall: `SFX_THUD`
- [ ] Test: game runs without audio errors. No crashes.

**Size: S**

---

### CARD 6.5 — Final cleanup and ROM bake

**Acceptance:** Full playthrough from title to win (or death) with no crashes, no visual corruption. Runs on real GBC hardware or accurate emulator.

- [ ] Play full run: title → descend to 10 → get Amulet → ascend to 1 → win
- [ ] Play alternate run: start → die → game over → restart works
- [ ] Verify no VRAM tearing: all tile map swaps happen in vblank via HDMA
- [ ] Verify RAM usage: well under 8 KB WRAM
- [ ] Remove debug code, dead functions, unused variables
- [ ] Verify ROM size in emulator or via `GBFScan`
- [ ] Test on SameBoy (accurate GBC emulator, picky about timing)
- [ ] If possible: test on real GBC hardware via flash cart
- [ ] Name final ROM `gbrogue.gb`
- [ ] Write README: controls, credits, how to build

**Size: L**

---

## FINAL GATE — Ready to Ship Checklist

Before calling it done, verify all of these in one session:

- [ ] Title screen → START → first dungeon appears (first-person 3D corridor)
- [ ] Walk forward with D-pad — smooth interpolation, correct corridor geometry
- [ ] Rotate left/right — smooth 90° turn with fog-of-war fade
- [ ] Enemy appears in corridor ahead at correct distance and size
- [ ] Bump into enemy — combat messages, enemy dies
- [ ] Enemy at fog edge = dark silhouette, brightens as you approach
- [ ] Pick up items, open inventory, use potion
- [ ] Equip weapon/armor, see combat stats change
- [ ] Hunger messages, eat food, hunger resets
- [ ] Descend stairs → new level, harder monsters
- [ ] Reach depth 10, grab Amulet, ascend, win
- [ ] Die to monster → death screen, restart clean

---

## TOTAL CARDS: 34 (+ final gate checklist)

### Card count by phase:

| Phase | Cards | Sizes |
|-------|-------|-------|
| 0 — Scaffold | 4 | All S |
| 1 — 3D Renderer | 7 | 1 S, 5 M, 2 L |
| 2 — Player | 4 | 1 S, 3 M |
| 3 — Monsters & Enemies | 7 | 2 S, 3 M, 2 L |
| 4 — Items | 6 | 1 S, 3 M, 2 L |
| 5 — Game Loop | 4 | 1 S, 3 M |
| 6 — Polish | 5 | 3 S, 1 M, 1 L |

### Suggested first pull into Open:

| Card | What |
|------|------|
| **0.1** | Install GBDK + emulator |
| **0.3** | "Hello world" GBC ROM |
| **0.4** | Single pre-rendered corridor view on screen |

These three prove your entire pipeline works. Once 0.4 is Done, everything else is just scaling up.
