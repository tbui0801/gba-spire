# GBA Spire — Complete Code Manual

> A Slay the Spire clone for Game Boy Advance, built with the Butano engine.
> 
> **ROM:** `gba_spire.gba` (~353 KB) · **Resolution:** 240×160 · **Build:** Make + devkitARM + Butano

---

## Table of Contents

1. [Project Structure](#1-project-structure)
2. [How to Build](#2-how-to-build)
3. [Game Flow & Scenes](#3-game-flow--scenes)
4. [Controls](#4-controls)
5. [Card System](#5-card-system)
6. [Combat Engine](#6-combat-engine)
7. [Enemy System](#7-enemy-system)
8. [Relic System](#8-relic-system)
9. [Potion System](#9-potion-system)
10. [Orb System (Defect)](#10-orb-system-defect)
11. [Map & Progression](#11-map--progression)
12. [Sprite Generation](#12-sprite-generation)
13. [How-To Guides](#13-how-to-guides)
14. [Complete Card List](#14-complete-card-list)
15. [Complete Relic List](#15-complete-relic-list)
16. [Complete Potion List](#16-complete-potion-list)
17. [File Reference](#17-file-reference)

---

## 1. Project Structure

```
gba-spire/
├── include/                    ← All game header files (logic + data)
│   │
│   │── gs_scene.h              ← Abstract scene base class
│   │── gs_rng.h                ← Random number generator
│   │
│   │── ── CARD DATABASE (split by character) ──
│   │── gs_card.h               ← Card types, enums, get_card() — includes the 3 below
│   │── gs_cards_ironclad.h     ← Ironclad card definitions (IDs 0-44)
│   │── gs_cards_silent.h       ← Silent card definitions (IDs 45-87)
│   │── gs_cards_defect.h       ← Defect card definitions (IDs 88-130)
│   │
│   │── ── COMBAT ENGINE (split by character) ──
│   │── gs_combat_state.h       ← Combat struct, turn flow, relics — includes the 4 below
│   │── gs_execute_ironclad.h   ← Ironclad card execution (cases 0-44)
│   │── gs_execute_silent.h     ← Silent card execution (cases 45-87)
│   │── gs_execute_defect.h     ← Defect card execution (cases 88-130)
│   │── gs_orbs.h               ← Defect orb system (channel, evoke, passives)
│   │
│   │── ── CARD SPRITES (split by character) ──
│   │── gs_card_sprites.h       ← create_card_sprite() factory — includes the 3 below
│   │── gs_sprites_ironclad.h   ← Sprite includes for IDs 0-44
│   │── gs_sprites_silent.h     ← Sprite includes for IDs 45-87
│   │── gs_sprites_defect.h     ← Sprite includes for IDs 88-130
│   │
│   │── ── GAME SYSTEMS ──
│   │── gs_player.h             ← Player state, deck, orbs, character class
│   │── gs_enemy.h              ← Enemy types, AI, and state
│   │── gs_relic.h              ← 16 relic definitions
│   │── gs_potion.h             ← 10 potion definitions
│   │── gs_map.h                ← 15-floor map generation
│   │── gs_game_state.h         ← Global state + reward generation
│   │
│   │── ── SCENE HEADERS ──
│   │── gs_title_scene.h        ← Title/menu/character select
│   │── gs_map_scene.h          ← Map navigation
│   │── gs_combat_scene.h       ← Combat UI
│   │── gs_reward_scene.h       ← Post-combat rewards
│   │── gs_rest_scene.h         ← Rest sites
│   │── gs_event_scene.h        ← Random events
│   │── gs_game_over_scene.h    ← Game over / victory
│   │── gs_compendium_scene.h   ← Card browser
│   │
│   │── ── SAVE SYSTEM ──
│   └── gs_save.h               ← SRAM save/load (auto-save on map entry)
│
├── src/                        ← Scene implementations
│   ├── main.cpp                ← Main loop & scene manager
│   ├── gs_title_scene.cpp
│   ├── gs_map_scene.cpp
│   ├── gs_combat_scene.cpp
│   ├── gs_reward_scene.cpp
│   ├── gs_rest_scene.cpp
│   ├── gs_event_scene.cpp
│   ├── gs_game_over_scene.cpp
│   └── gs_compendium_scene.cpp
│
├── graphics/                   ← All .bmp + .json sprite/background files
│   ├── c000.bmp ... c130.bmp   ← 131 card sprites (32×32, 4-bit indexed)
│   ├── c000.json ... c130.json ← Butano sprite metadata
│   ├── player_ironclad.bmp     ← Character sprites (32×32)
│   ├── player_silent.bmp
│   ├── player_defect.bmp
│   ├── player_watcher.bmp
│   ├── enemy_jawworm.bmp       ← Enemy sprites
│   ├── enemy_cultist.bmp
│   ├── enemy_louse.bmp
│   ├── enemy_boss.bmp
│   ├── bg_title.bmp            ← Background tiles (256×256)
│   ├── bg_combat.bmp
│   ├── bg_map.bmp
│   ├── node_*.bmp              ← Map node icons (16×16)
│   ├── icon_*.bmp              ← UI icons (heart, shield, energy)
│   ├── intent_*.bmp            ← Enemy intent icons
│   └── ci_*.bmp                ← Shared icon sprites (legacy, unused)
│
├── gen_icons.py                ← Python: generates all 131 card sprites
├── gen_backgrounds.py          ← Python: generates background tiles
├── gen_cards.py                ← Python: older card sprite generator (legacy)
├── Makefile                    ← Build configuration
├── gba_spire.gba              ← Compiled ROM
└── build/                      ← Compiled objects (auto-generated)
```

### Key Architecture Principle

**Most game logic lives in header files** (`include/`). The `.cpp` files are mainly UI/rendering code for each scene. This means:

- To change **card effects** → edit `gs_combat_state.h`
- To change **card stats** → edit `gs_card.h`
- To change **enemy behavior** → edit `gs_enemy.h`
- To change **what's on screen** → edit the `.cpp` files in `src/`

---

## 2. How to Build

### Prerequisites

| Tool | Purpose | Install |
|------|---------|---------|
| devkitPro + devkitARM | GBA compiler (arm-none-eabi-gcc) | `dkp-pacman -S gba-dev` |
| Python 3 + Pillow | Sprite generation | `pip3 install Pillow` |
| Butano engine | GBA framework | Must be at `../butano/butano/` |

### Environment Variables

Add to `~/.zshrc`:
```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITPRO/tools/bin:$PATH
```

### Build Commands

```bash
cd /Users/tbui/Desktop/code/gba-spire

# Step 1: Generate card sprites (only needed if you changed gen_icons.py)
python3 gen_icons.py

# Step 2: Compile the ROM
make -j$(sysctl -n hw.ncpu)

# Step 3: Clean build (if things get weird)
make clean && make -j$(sysctl -n hw.ncpu)

# Output: gba_spire.gba
```

### Testing

Open `gba_spire.gba` in any GBA emulator:
- **mGBA** (recommended) — best accuracy + debugger
- **VisualBoyAdvance** — also works fine

---

## 3. Game Flow & Scenes

```
┌─────────┐
│  TITLE   │ ← Press START → Menu → Character Select
└────┬─────┘
     │ New Game                    Compendium
     ▼                                 ▼
┌─────────┐                    ┌──────────────┐
│   MAP    │ ← navigate →      │  COMPENDIUM   │ ← browse all 131 cards
└────┬─────┘                    └──────────────┘
     │ select node
     ▼
┌──────────────────────────────────────┐
│  COMBAT / REST / EVENT (by node type) │
└────┬─────────────────────────────────┘
     │ victory
     ▼
┌──────────┐
│  REWARD   │ ← pick gold + 1 of 3 cards
└────┬──────┘
     │
     ▼ (back to MAP, repeat until floor 15)
┌──────────┐
│  VICTORY  │ or GAME OVER
└──────────┘
```

### Scene Types (defined in `gs_scene.h`)

| Enum | Scene | File |
|------|-------|------|
| `TITLE` | Title screen, menu, character select | `gs_title_scene.cpp` |
| `MAP` | Map navigation | `gs_map_scene.cpp` |
| `COMBAT` | Turn-based combat | `gs_combat_scene.cpp` |
| `REWARD` | Post-combat rewards | `gs_reward_scene.cpp` |
| `REST` | Rest sites + events (shared type) | `gs_rest_scene.cpp` / `gs_event_scene.cpp` |
| `GAME_OVER` | Death screen + compendium (shared type) | `gs_game_over_scene.cpp` / `gs_compendium_scene.cpp` |
| `VICTORY` | Boss victory screen | `gs_game_over_scene.cpp` |

### How Scene Routing Works (`main.cpp`)

The main loop creates a scene, runs it until `update()` returns a different scene type, then destroys it and creates the next scene. Special routing:

- **REST** type: checks if the map node is EVENT/SHOP → creates `event_scene`, otherwise `rest_scene`
- **GAME_OVER** type: checks if previous scene was TITLE → creates `compendium_scene`, otherwise `game_over_scene`

---

## 4. Controls

| Button | Title | Map | Combat | Reward/Rest/Event |
|--------|-------|-----|--------|-------------------|
| **D-Pad** | Navigate menu | Move cursor / scroll | Select card (L/R) / Switch target (U/D) | Navigate options |
| **A** | Confirm | Enter node | Play selected card | Select option |
| **B** | — | — | End turn | Skip / Back |
| **START** | Open menu | — | End turn | — |
| **L** | — | — | View draw pile | — |
| **R** | — | — | View discard pile | — |
| **SELECT** | — | — | Open potion menu | — |

---

## 5. Card System

### Where Cards Are Defined: `include/gs_card.h`

Every card is a `card_def` struct in the `card_database` array:

```cpp
struct card_def {
    int id;              // Unique ID (0-130)
    const char* name;    // Display name
    int cost;            // Energy cost (-1 = X, costs all energy)
    card_type type;      // ATTACK, SKILL, POWER, STATUS, CURSE
    card_rarity rarity;  // BASIC, COMMON, UNCOMMON, RARE, SPECIAL
    card_class card_char;// IRONCLAD, SILENT, DEFECT, NEUTRAL
    int value;           // Primary number (damage, block, etc.)
    int value2;          // Secondary number (hits, status amount, etc.)
    const char* description;
};
```

### Card ID Ranges

| Character | ID Range | Count | Color |
|-----------|----------|-------|-------|
| Ironclad | 0–44 | 45 | Red |
| Silent | 45–87 | 43 | Green |
| Defect | 88–130 | 43 | Blue |
| **Total** | **0–130** | **131** | |

### Card Types

| Type | Meaning |
|------|---------|
| `ATTACK` | Deals damage. Affected by Strength and Weak. |
| `SKILL` | Gains block, draws cards, etc. Block affected by Dexterity. |
| `POWER` | Permanent effect for the rest of combat. |
| `STATUS` | Negative card (e.g., Wound). |
| `CURSE` | Unplayable negative card. |

### Card Rarities

| Rarity | When You Get It |
|--------|-----------------|
| `BASIC` | Starter deck cards (Strike, Defend, etc.) |
| `COMMON` | 60% chance in rewards |
| `UNCOMMON` | 30% chance in rewards |
| `RARE` | 10% chance in rewards |
| `SPECIAL` | Never offered as reward (e.g., Shiv) |

### Starter Decks

**Ironclad** (80 HP): 5× Strike, 4× Defend, 1× Bash + Burning Blood relic

**Silent** (70 HP): 5× Strike, 5× Defend, 1× Neutralize, 1× Survivor + Ring of Snake relic

**Defect** (75 HP): 4× Strike, 4× Defend, 1× Zap, 1× Dualcast + Cracked Core relic

---

## 6. Combat Engine

### Where It Lives: `include/gs_combat_state.h`

The `combat_state` struct is the heart of the game. It manages:
- Turn phases
- Card execution
- Multi-enemy targeting
- Relic application
- Orb system (Defect)
- Potion usage

### Combat Phases

```
PLAYER_START → PLAYER_INPUT → CARD_ANIMATING → (repeat) → PLAYER_END
    ↑                                                          ↓
    └──── ENEMY_ANIMATING ← ENEMY_TURN ←──────────────────────┘
```

| Phase | What Happens |
|-------|-------------|
| `PLAYER_START` | Clear block, set energy, draw cards, apply turn-start relics |
| `PLAYER_INPUT` | Player picks cards to play (UI handles this) |
| `CARD_ANIMATING` | Brief pause after playing a card (15 frames) |
| `PLAYER_END` | Trigger orb passives, discard hand, go to enemy turn |
| `ENEMY_TURN` | Apply Noxious Fumes, all enemies execute their turns |
| `ENEMY_ANIMATING` | Brief pause after enemy turn (30 frames) |
| `COMBAT_WON` | All enemies dead |
| `COMBAT_LOST` | Player HP ≤ 0 |

### Damage Calculation

When a card deals damage:
```
base_damage = card.value + player_status.strength
if player is Weak: damage = damage * 3/4  (25% reduction)
if enemy is Vulnerable: damage = damage * 3/2  (50% bonus, applied in enemy.take_damage)
damage is reduced by enemy's block first
```

When a card gives block:
```
block = card.value + player_status.dexterity
```

### Card Execution: The Big Switch Statement

Every card's effect is in `combat_state::execute_card()` — a massive switch on `card.id`:

```cpp
void execute_card(const card_def& card, int energy_spent) {
    int damage = card.value + player_status.strength;
    if(player_status.weak > 0 && card.type == card_type::ATTACK)
        damage = damage * 3 / 4;
    int block_amount = card.value + player_status.dexterity;
    enemy_state& target = enemies[target_enemy];

    switch(card.id) {
        case 0: target.take_damage(damage); break;  // Strike
        case 1: player_status.block += block_amount; break;  // Defend
        // ... 129 more cases ...
    }
}
```

### After a Card Is Played

1. `combat_cards_played++` — counted for relic triggers
2. `apply_relics(ON_CARD_PLAY)` — check relics like Ornamental Fan
3. If ATTACK: `combat_attacks_played++` + `apply_relics(ON_ATTACK_PLAY)` — check Kunai, Shuriken
4. Card is either **exhausted** (removed from combat) or **discarded**
5. Special: Anger (ID 7) copies itself to discard pile

### Cards That Exhaust

These card IDs are hardcoded to exhaust: `43` (Impervious), `79` (Adrenaline), `80` (Die Die Die), `42` (Offering), `31` (Disarm), `69` (Catalyst), `18` (Warcry).

To make a new card exhaust, add its ID to this check in `play_selected_card()`:
```cpp
bool should_exhaust = (card_id == 43 || card_id == 79 || ...);
```

### Multi-Enemy Targeting

- Up to 3 enemies per fight (`MAX_ENEMIES = 3`)
- `target_enemy` tracks which enemy is selected
- Up/Down in combat switches target
- AOE cards (Cleave, Whirlwind, etc.) loop over all alive enemies
- `alive_enemy_count()` and `validate_target()` keep things consistent

---

## 7. Enemy System

### Where It Lives: `include/gs_enemy.h`

### Enemy Types

| ID | Name | HP | Base ATK | Notes |
|----|------|----|----------|-------|
| 0 | Jaw Worm | 40-44 | 11 | Alternates: attack, attack+block, block |
| 1 | Cultist | 48-54 | 6 | Turn 1: buff (+3 str), then attacks |
| 2 | Red Louse | 10-15 | 5-7 | 75% attack, 25% buff |
| 3 | Green Louse | 11-17 | 5-7 | Same as Red Louse |
| 4 | Gremlin Nob | 82-86 | 14 | Elite |
| 5 | Lagavulin | 109-111 | 18 | Elite |
| 6 | Sentry | 38-42 | 9 | Elite |
| 7 | Slime Boss | 140 | 35 | Boss |
| 8 | The Guardian | 240 | 32 | Boss |
| 9 | Hexaghost | 250 | 6 | Boss |

### Enemy AI

Each enemy has an `intent` that determines what they'll do. The intent is visible to the player via icons above the enemy.

AI is in `enemy_state::roll_intent()` — a switch on `enemy_type`:

- **Jaw Worm**: Cycles through attack → attack+defend → defend (3-turn pattern)
- **Cultist**: Buffs on turn 1, then attacks every turn
- **Louse**: 75% chance attack (5-7 dmg), 25% chance buff (+3 str)
- **Default**: Alternates attack and defend

### Enemy Status Effects

```cpp
struct enemy_state {
    int strength = 0;      // Bonus damage
    int vulnerable = 0;    // Turns of 50% extra damage taken
    int weak = 0;          // Turns of 25% less damage dealt
    int block = 0;         // Damage shield
};
```

---

## 8. Relic System

### Where It Lives: `include/gs_relic.h`

Relics are passive items that trigger at specific moments. The player collects them throughout the run.

### How Relics Trigger

`combat_state::apply_relics(relic_trigger)` is called at key moments:

| Trigger | When Called |
|---------|-----------|
| `ON_COMBAT_START` | First turn of combat (after drawing cards) |
| `ON_CARD_PLAY` | After any card is played |
| `ON_ATTACK_PLAY` | After an attack card is played |
| `ON_COMBAT_END` | When combat is won |

The actual effects are in a switch statement inside `apply_relics()`.

### Relic List

| ID | Name | Trigger | Effect |
|----|------|---------|--------|
| 0 | Burning Blood | Combat End | Heal 6 HP (Ironclad starter) |
| 1 | Ring of Snake | Combat Start | Draw 2 extra on turn 1 (Silent starter) |
| 2 | Vajra | Combat Start | +1 Strength |
| 3 | Oddly Smooth Stone | Combat Start | +1 Dexterity |
| 4 | Bag of Marbles | Combat Start | All enemies start Vulnerable 1 |
| 5 | Anchor | Combat Start | Start with 10 Block |
| 6 | Lantern | Combat Start | +1 Energy on turn 1 |
| 7 | Blood Vial | Combat Start | Heal 2 HP |
| 8 | Pen Nib | Attack Play | Every 10 attacks: double damage (not fully implemented) |
| 9 | Meat on Bone | Combat End | If below 50% HP: heal 12 |
| 10 | Ornamental Fan | Card Play | Every 3 cards: gain 4 Block |
| 11 | Kunai | Attack Play | Every 3 attacks: +1 Dexterity |
| 12 | Shuriken | Attack Play | Every 3 attacks: +1 Strength |
| 13 | Dead Branch | Passive | On Exhaust: add random card (not fully implemented) |
| 14 | Tough Bandages | Passive | On Discard: gain 3 Block (not fully implemented) |
| 15 | Cracked Core | Combat Start | Channel 1 Lightning (Defect starter) |

### How Relics Are Obtained

- **Starter relic**: Given at game start based on character
- **Elite fights**: Drop a random relic (ID 2-14, no duplicates)
- Player can hold up to `MAX_RELICS = 10` relics

---

## 9. Potion System

### Where It Lives: `include/gs_potion.h`

Potions are consumable items used during combat via the SELECT button.

### Potion List

| ID | Name | Effect | Value |
|----|------|--------|-------|
| 0 | Blood Potion | Heal HP | 20 |
| 1 | Block Potion | Gain Block | 12 |
| 2 | Strength Potion | +Strength | 2 |
| 3 | Dex Potion | +Dexterity | 2 |
| 4 | Energy Potion | +Energy | 2 |
| 5 | Swift Potion | Draw cards | 3 |
| 6 | Fire Potion | Damage target | 20 |
| 7 | Explosive Potion | Damage ALL | 10 |
| 8 | Fear Potion | Apply Vulnerable | 3 |
| 9 | Weak Potion | Apply Weak | 3 |

### How Potions Work

- Player has 3 potion slots (`MAX_POTIONS = 3`)
- Empty slots hold `-1` (`NO_POTION`)
- 40% chance to get a random potion after each combat victory
- Used via `combat_state::use_potion(slot)`

---

## 10. Orb System (Defect)

### Where It Lives: `include/gs_combat_state.h`

The Defect character has a unique orb mechanic. Orbs sit in slots and provide passive effects each turn, plus a stronger "evoke" effect when removed.

### Orb Slots

- Base: 3 slots (`BASE_ORB_SLOTS`)
- Max: 6 slots (`MAX_ORB_SLOTS`)
- Capacitor card adds +2 slots
- Consume card: +2 Focus but -1 slot

### Channeling an Orb

When you channel an orb (`channel_orb(type)`):
1. If all slots are full → **evoke** the front orb first, shift others forward
2. Place new orb in the next empty slot
3. If it's Lightning → increment `player->lightning_channeled` (for Thunder Strike)

### Orb Types

| Orb | Passive (end of turn) | Evoke (when removed) |
|-----|----------------------|---------------------|
| ⚡ Lightning | Deal 3+focus to random enemy | Deal 8+focus to random enemy (or ALL if Electrodynamics) |
| ❄ Frost | Gain 2+focus Block | Gain 5+focus Block |
| 🌑 Dark | Accumulate 6+focus damage | Deal accumulated damage to lowest HP enemy |
| ⚡ Plasma | Gain 1 Energy | Gain 2 Energy |

### Focus

`focus` is a stat that increases both passive and evoke values. Gained from:
- Defragment card (+1 Focus)
- Consume card (+2 Focus, -1 slot)
- Lost from Hyperbeam (-3 Focus)

### Loop

The `loop_bonus` variable (from the Loop card) makes the **front orb** trigger its passive extra times.

### Electrodynamics

When `lightning_hits_all = true`, Lightning orb evokes hit ALL enemies instead of one random enemy.

---

## 11. Map & Progression

### Where It Lives: `include/gs_map.h`

### Map Structure

- **15 floors** (`MAP_ROWS = 15`), **3 columns** (`MAP_COLS = 3`)
- Each floor has 3 nodes you can choose from
- You can move to the same column or adjacent columns (diagonal movement allowed)

### Node Types

| Type | Frequency | What Happens |
|------|-----------|-------------|
| MONSTER | Most common | Combat (1-3 enemies) |
| ELITE | Floors 4, 10 (40% chance) | Hard fight, drops relic |
| REST | Floor 7 guaranteed, others random | Heal 30% HP or Smith (+5 HP) |
| EVENT | Random | 5 different random events |
| SHOP | Random | Currently routes to event |
| BOSS | Floor 15 only | Slime Boss, The Guardian, or Hexaghost |

### Multi-Enemy Encounters

| Floor | 1 Enemy | 2 Enemies | 3 Enemies |
|-------|---------|-----------|-----------|
| 0-2 | 100% | 0% | 0% |
| 3-5 | 60% | 40% | 0% |
| 6+ | 45% | 40% | 15% |

### Events (defined in `gs_event_scene.cpp`)

| Event | Option A | Option B |
|-------|----------|----------|
| Mysterious Shrine | +10 max HP | +50 gold |
| Wandering Merchant | -30 gold, +25 HP | Decline |
| Treasure Chest | Gain 30-60 gold | Gain a random card |
| Dark Ritual | -10 HP, +2 random cards | Refuse |
| Enchanted Fountain | Full heal | Remove a non-basic card |

---

## 12. Sprite Generation

### Card Sprites: `gen_icons.py`

This Python script generates all 131 card sprite BMPs. Each sprite is:
- **32×32 pixels**, 4-bit indexed (16 colors)
- Magenta `(255, 0, 255)` = transparent (palette index 0)

### What Each Card Sprite Contains

```
┌──────────────────────┐
│ ┌──────┐             │  ← Cost box (top-left)
│ │ cost │             │
│ └──────┘             │
│                      │
│    [icon silhouette] │  ← Center area (13 different icons)
│                      │
│ ┌──────────────────┐ │
│ │   CARD NAME      │ │  ← Label area (bottom, 1-2 lines)
│ └──────────────────┘ │
└──────────────────────┘
```

### The 13 Icon Silhouettes

| Index | Function | Looks Like | Used For |
|-------|----------|-----------|----------|
| 0 | `icon_atk` | Sword | Single-target attacks |
| 1 | `icon_def` | Shield | Block/defense cards |
| 2 | `icon_dbf` | Skull | Debuff cards (Weak, Vuln) |
| 3 | `icon_aoe` | Spiral | AOE damage cards |
| 4 | `icon_cmb` | Shield+Sword | Attack+Block combo cards |
| 5 | `icon_x2` | Double lines | Multi-hit cards |
| 6 | `icon_drw` | Cards | Draw/discard cards |
| 7 | `icon_buf` | Arrow up | Buff/Power cards |
| 8 | `icon_psn` | Droplet | Poison/debuff cards |
| 9 | `icon_zap` | Lightning bolt | Lightning orb cards |
| 10 | `icon_ice` | Snowflake | Frost orb cards |
| 11 | `icon_orb` | Circle | Orb manipulation cards |
| 12 | `icon_spl` | Star | Special/misc cards |

### The 3 Color Palettes

| Key | Character | Primary Colors |
|-----|-----------|---------------|
| `'r'` | Ironclad | Dark red → bright red → orange |
| `'g'` | Silent | Dark green → bright green → lime |
| `'b'` | Defect | Dark blue → bright blue → cyan |

### Card Name Labels

Each card has a short display name (up to ~7 characters) rendered in a tiny 3×5 pixel font:
- Names ≤ 6 chars: single centered line
- Names > 6 chars: split into 2 lines at the nearest space

### The CARDS List

Each entry in the `CARDS` list is:
```python
(card_id, "filename", icon_index, palette_key, "DISPLAY NAME")
```

Example:
```python
(0, "c000", 0, 'r', "STRIKE"),   # ID 0, sword icon, red, "STRIKE"
(88, "c088", 9, 'b', "ZAP"),     # ID 88, lightning icon, blue, "ZAP"
```

### Background Sprites: `gen_backgrounds.py`

Generates 3 background tile images (256×256, 8-bit):
- `bg_title.bmp` — Dark with spire silhouette
- `bg_combat.bmp` — Dungeon stone pattern
- `bg_map.bmp` — Parchment texture

---

## 13. How-To Guides

### How to Add a New Card

**Step 1: Add to card database** (`include/gs_card.h`)

Add a new entry at the end of the appropriate character section:
```cpp
{131, "My Card", 2, card_type::ATTACK, card_rarity::UNCOMMON,
 card_class::IRONCLAD, 15, 2, "Deal 15 dmg. Apply 2 Vuln."},
```

Update the count:
```cpp
constexpr int CARD_COUNT = 132;  // was 131
```

If it's Ironclad, also update:
```cpp
constexpr int IRONCLAD_CARD_COUNT = 46;  // was 45
```

**Step 2: Add card execution** (`include/gs_combat_state.h`)

Add a case to `execute_card()`:
```cpp
case 131:  // My Card
    target.take_damage(damage);
    target.vulnerable += card.value2;
    break;
```

**Step 3: Add sprite definition** (`gen_icons.py`)

Add to the `CARDS` list:
```python
(131, "c131", 0, 'r', "MY CARD"),  # sword icon, red palette
```

**Step 4: Add sprite include** (`include/gs_card_sprites.h`)

Add the include:
```cpp
#include "bn_sprite_items_c131.h"
```

Add the case to `create_card_sprite()`:
```cpp
case 131: return bn::sprite_items::c131.create_sprite(x, y);
```

**Step 5: If it should exhaust**, add its ID to the exhaust check in `play_selected_card()`:
```cpp
bool should_exhaust = (card_id == 43 || ... || card_id == 131);
```

**Step 6: Regenerate sprites and rebuild**
```bash
python3 gen_icons.py
make clean && make -j$(sysctl -n hw.ncpu)
```

---

### How to Add a New Relic

**Step 1: Add to relic database** (`include/gs_relic.h`)

```cpp
{16, "My Relic", "Description text.",
    relic_trigger::ON_COMBAT_START, relic_effect::GAIN_STRENGTH, 3},
```

Update: `constexpr int RELIC_COUNT = 17;`

**Step 2: Add effect** (`include/gs_combat_state.h`)

Add a case to `apply_relics()`:
```cpp
case 16:  // My Relic
    if(trigger == relic_trigger::ON_COMBAT_START)
        player_status.strength += relic.value;
    break;
```

**Step 3: Rebuild**: `make clean && make`

---

### How to Add a New Enemy

**Step 1: Add enum** (`include/gs_enemy.h`)

```cpp
enum class enemy_type {
    // ... existing ...
    MY_ENEMY,
    ENEMY_TYPE_COUNT  // keep this last
};
```

**Step 2: Add definition** (in `enemy_defs[]`)

```cpp
{"My Enemy", 50, 60, 12, 5},  // name, hp_min, hp_max, atk, blk
```

**Step 3: Add AI** (in `roll_intent()`)

```cpp
case enemy_type::MY_ENEMY:
    if(turn_count % 2 == 0) {
        intent = enemy_intent::ATTACK;
        intent_damage = def.base_attack + strength;
    } else {
        intent = enemy_intent::DEFEND;
    }
    break;
```

**Step 4: Add sprite** — Create a 32×32 BMP in `graphics/` and add a `.json` file.

**Step 5: Add to combat scene** (`src/gs_combat_scene.cpp` in `create_enemy_sprites()`)

**Step 6: Add to map encounters** (`include/gs_map.h` in `assign_encounter()`)

---

### How to Add a New Potion

**Step 1: Add to potion database** (`include/gs_potion.h`)

```cpp
{10, "My Potion", "Gain 3 Energy.",
    potion_effect::GAIN_ENERGY, 3},
```

Update: `constexpr int POTION_COUNT = 11;`

**Step 2: Rebuild**: `make clean && make`

(Potion effects are already handled generically in `combat_state::use_potion()` via the `potion_effect` enum — no extra code needed unless you add a new effect type.)

---

### How to Change Character Stats

Edit `include/gs_player.h` in `init_starter_deck()`:

```cpp
if(character == character_class::IRONCLAD) {
    hp = 80;      // ← change starting HP
    max_hp = 80;  // ← change max HP
    // Modify starter deck:
    for(int i = 0; i < 5; ++i) deck.push_back(0);  // 5 Strikes
    for(int i = 0; i < 4; ++i) deck.push_back(1);  // 4 Defends
    deck.push_back(2);  // Bash
    relics.push_back(0); // Burning Blood
}
```

---

### How to Change a Card's Sprite Appearance

Edit `gen_icons.py`:

1. **Change the icon**: Modify the icon index in the `CARDS` list (0-12)
2. **Change the color**: Change the palette key (`'r'`, `'g'`, `'b'`)
3. **Change the name label**: Change the display name string
4. **Change an icon shape**: Edit the corresponding `icon_*()` function
5. **Change palette colors**: Edit `RED_PAL`, `GREEN_PAL`, or `BLUE_PAL`

Then: `python3 gen_icons.py && make clean && make`

---

### How to Add a New Character

This is a bigger change. You'd need to:

1. **Add to `character_class` enum** in `gs_player.h`
2. **Add starter deck** in `init_starter_deck()`
3. **Add card definitions** in `gs_card.h` (new ID range)
4. **Add card execution cases** in `gs_combat_state.h`
5. **Add character sprite** in `graphics/`
6. **Update character select** in `gs_title_scene.cpp`
7. **Update sprite loading** in `gs_combat_scene.cpp` and `gs_map_scene.cpp`
8. **Add card sprites** in `gen_icons.py` (new palette + entries)
9. **Update reward filtering** in `gs_game_state.h`

---

## 14. Complete Card List

### Ironclad (IDs 0-44, Red)

| ID | Name | Cost | Type | Rarity | Value | Value2 | Effect |
|----|------|------|------|--------|-------|--------|--------|
| 0 | Strike | 1 | ATK | Basic | 6 | 0 | Deal 6 damage |
| 1 | Defend | 1 | SKL | Basic | 5 | 0 | Gain 5 Block |
| 2 | Bash | 2 | ATK | Common | 8 | 2 | Deal 8 dmg, 2 Vuln |
| 3 | Cleave | 1 | ATK | Common | 8 | 0 | Deal 8 to ALL |
| 4 | Iron Wave | 1 | ATK | Common | 5 | 5 | 5 Block + 5 dmg |
| 5 | Pommel Strike | 1 | ATK | Common | 9 | 1 | 9 dmg, draw 1 |
| 6 | Twin Strike | 1 | ATK | Common | 5 | 2 | 5 dmg twice |
| 7 | Anger | 0 | ATK | Common | 6 | 0 | 6 dmg, copy to discard |
| 8 | Body Slam | 1 | ATK | Common | 0 | 0 | Dmg = your Block |
| 9 | Clash | 0 | ATK | Common | 14 | 0 | 14 dmg (only if hand is all attacks) |
| 10 | Sword Boomerang | 1 | ATK | Common | 3 | 3 | 3 dmg × 3 random |
| 11 | Headbutt | 1 | ATK | Common | 9 | 0 | 9 dmg |
| 12 | Wild Strike | 1 | ATK | Common | 12 | 0 | 12 dmg, shuffle Wound |
| 13 | Thunderclap | 1 | ATK | Common | 4 | 1 | 4 to ALL, Vuln 1 ALL |
| 14 | Armaments | 1 | SKL | Common | 5 | 0 | 5 Block |
| 15 | Shrug It Off | 1 | SKL | Common | 8 | 1 | 8 Block, draw 1 |
| 16 | True Grit | 1 | SKL | Common | 7 | 0 | 7 Block, exhaust random |
| 17 | Flex | 0 | SKL | Common | 2 | 0 | +2 Str this turn |
| 18 | Warcry | 0 | SKL | Common | 1 | 0 | Draw 1. Exhaust. |
| 19 | Havoc | 1 | SKL | Common | 0 | 0 | (Simplified: no-op) |
| 20 | Carnage | 2 | ATK | Uncommon | 20 | 0 | 20 dmg |
| 21 | Uppercut | 2 | ATK | Uncommon | 13 | 1 | 13 dmg, 1 Weak+Vuln |
| 22 | Hemo Strike | 2 | ATK | Uncommon | 15 | 3 | Lose 3 HP, 15 dmg |
| 23 | Whirlwind | X | ATK | Uncommon | 5 | 0 | 5 to ALL × X times |
| 24 | Rampage | 1 | ATK | Uncommon | 8 | 5 | 8 dmg (+5 each play, simplified) |
| 25 | Clothesline | 2 | ATK | Uncommon | 12 | 2 | 12 dmg, 2 Weak |
| 26 | Battle Trance | 0 | SKL | Uncommon | 3 | 0 | Draw 3 |
| 27 | Flame Barrier | 2 | SKL | Uncommon | 12 | 4 | 12 Block, 4 dmg when hit |
| 28 | Ghostly Armor | 1 | SKL | Uncommon | 10 | 0 | 10 Block |
| 29 | Bloodletting | 0 | SKL | Uncommon | 3 | 2 | Lose 3 HP, +2 Energy |
| 30 | Entrench | 2 | SKL | Uncommon | 0 | 0 | Double your Block |
| 31 | Disarm | 1 | SKL | Uncommon | 2 | 0 | Enemy -2 Str (as Weak). Exhaust. |
| 32 | Power Through | 1 | SKL | Uncommon | 15 | 0 | 15 Block |
| 33 | Second Wind | 1 | SKL | Uncommon | 5 | 0 | Exhaust non-attacks, 5 Block each |
| 34 | Spot Weakness | 1 | SKL | Uncommon | 3 | 0 | If enemy attacks: +3 Str |
| 35 | Inflame | 1 | PWR | Uncommon | 2 | 0 | +2 Strength |
| 36 | Metallicize | 1 | PWR | Uncommon | 3 | 0 | +3 Block (simplified: instant) |
| 37 | Combust | 1 | PWR | Uncommon | 1 | 5 | Lose 1 HP, 5 dmg to ALL |
| 38 | Rupture | 1 | PWR | Uncommon | 1 | 0 | +1 Str (simplified: instant) |
| 39 | Bludgeon | 3 | ATK | Rare | 32 | 0 | 32 dmg |
| 40 | Feed | 1 | ATK | Rare | 10 | 3 | 10 dmg, kill: +3 max HP |
| 41 | Reaper | 2 | ATK | Rare | 4 | 0 | 4 to ALL, heal damage dealt |
| 42 | Offering | 0 | SKL | Rare | 6 | 3 | Lose 6 HP, +2 Energy, draw 3. Exhaust. |
| 43 | Impervious | 2 | SKL | Rare | 30 | 0 | 30 Block. Exhaust. |
| 44 | Demon Form | 3 | PWR | Rare | 2 | 0 | +2 Str (simplified: instant) |

### Silent (IDs 45-87, Green)

| ID | Name | Cost | Type | Rarity | Value | Value2 | Effect |
|----|------|------|------|--------|-------|--------|--------|
| 45 | Neutralize | 0 | ATK | Basic | 3 | 1 | 3 dmg, 1 Weak |
| 46 | Survivor | 1 | SKL | Basic | 8 | 1 | 8 Block, discard 1 random |
| 47 | Shiv | 0 | ATK | Special | 4 | 0 | 4 dmg (never in rewards) |
| 48 | Dagger Spray | 1 | ATK | Common | 4 | 2 | 4 dmg twice |
| 49 | Poisoned Stab | 1 | ATK | Common | 5 | 3 | 5 dmg, 3 Vuln (as poison) |
| 50 | Quick Slash | 1 | ATK | Common | 8 | 1 | 8 dmg, draw 1 |
| 51 | Flying Knee | 1 | ATK | Common | 10 | 1 | 10 dmg, +1 Energy |
| 52 | Sucker Punch | 1 | ATK | Common | 7 | 1 | 7 dmg, 1 Weak |
| 53 | Slice | 0 | ATK | Common | 6 | 0 | 6 dmg |
| 54 | Dagger Throw | 1 | ATK | Common | 9 | 1 | 9 dmg, draw 1, discard 1 |
| 55 | Predator | 2 | ATK | Common | 15 | 2 | 15 dmg |
| 56 | Blade Dance | 1 | SKL | Common | 3 | 0 | 3 Shiv attacks (4 dmg each) |
| 57 | Deflect | 0 | SKL | Common | 4 | 0 | 4 Block |
| 58 | Dodge and Roll | 1 | SKL | Common | 4 | 4 | 8 Block total |
| 59 | Backflip | 1 | SKL | Common | 5 | 2 | 5 Block, draw 2 |
| 60 | Prepared | 0 | SKL | Common | 1 | 1 | Draw 1, discard 1 |
| 61 | Outmaneuver | 1 | SKL | Common | 2 | 0 | +2 Energy |
| 62 | Cloak and Dagger | 1 | SKL | Common | 6 | 1 | 6 Block + 1 Shiv attack |
| 63 | Deadly Poison | 1 | SKL | Uncommon | 5 | 0 | 5 Vuln (as poison) |
| 64 | Leg Sweep | 2 | SKL | Uncommon | 11 | 2 | 11 Block, 2 Weak |
| 65 | Dash | 2 | ATK | Uncommon | 10 | 10 | 10 dmg + 10 Block |
| 66 | Skewer | X | ATK | Uncommon | 7 | 0 | 7 dmg × X times |
| 67 | Riddle with Holes | 2 | ATK | Uncommon | 3 | 5 | 3 dmg × 5 |
| 68 | Eviscerate | 3 | ATK | Uncommon | 7 | 3 | 7 dmg × 3 |
| 69 | Catalyst | 1 | SKL | Uncommon | 0 | 0 | Double enemy Vuln. Exhaust. |
| 70 | Blur | 1 | SKL | Uncommon | 5 | 0 | 5 Block (stays next turn, simplified) |
| 71 | Escape Plan | 0 | SKL | Uncommon | 3 | 1 | Draw 1, +3 Block |
| 72 | Noxious Fumes | 1 | PWR | Uncommon | 2 | 0 | Each turn: 2 dmg to ALL enemies |
| 73 | Accuracy | 1 | PWR | Uncommon | 3 | 0 | +3 Str (Shiv bonus) |
| 74 | Footwork | 1 | PWR | Uncommon | 2 | 0 | +2 Dexterity |
| 75 | Caltrops | 1 | PWR | Uncommon | 3 | 0 | When hit: 3 dmg back |
| 76 | Envenom | 2 | PWR | Uncommon | 1 | 0 | (Simplified: no-op) |
| 77 | Thousand Cuts | 2 | PWR | Uncommon | 1 | 0 | 1 dmg to ALL (simplified: instant) |
| 78 | After Image | 1 | PWR | Uncommon | 1 | 0 | +1 Block (simplified: instant) |
| 79 | Adrenaline | 0 | SKL | Rare | 1 | 2 | +1 Energy, draw 2. Exhaust. |
| 80 | Die Die Die | 1 | ATK | Rare | 13 | 0 | 13 to ALL. Exhaust. |
| 81 | Glass Knife | 1 | ATK | Rare | 8 | 2 | 8 dmg × 2 |
| 82 | Bullet Time | 3 | SKL | Rare | 0 | 0 | +3 Energy (simplified) |
| 83 | Phantasmal Killer | 1 | SKL | Rare | 0 | 0 | Big Str boost (simplified) |
| 84 | Grand Finale | 0 | ATK | Rare | 50 | 0 | 50 dmg if draw pile empty |
| 85 | Wraith Form | 3 | PWR | Rare | 2 | 1 | +2 Dex (simplified) |
| 86 | Corpse Explode | 2 | SKL | Rare | 6 | 0 | 6 Vuln + 6 dmg |
| 87 | Tools of Trade | 1 | PWR | Rare | 1 | 1 | Draw 1 (simplified) |

### Defect (IDs 88-130, Blue)

| ID | Name | Cost | Type | Rarity | Value | Value2 | Effect |
|----|------|------|------|--------|-------|--------|--------|
| 88 | Zap | 1 | SKL | Basic | 1 | 0 | Channel 1 Lightning |
| 89 | Dualcast | 1 | SKL | Basic | 0 | 0 | Evoke front orb twice |
| 90 | Ball Lightning | 1 | ATK | Common | 7 | 1 | 7 dmg + channel Lightning |
| 91 | Cold Snap | 1 | ATK | Common | 6 | 1 | 6 dmg + channel Frost |
| 92 | Beam Cell | 0 | ATK | Common | 3 | 1 | 3 dmg, 1 Vuln |
| 93 | Compile Driver | 1 | ATK | Common | 7 | 0 | 7 dmg, draw per orb |
| 94 | Go for Eyes | 0 | ATK | Common | 3 | 1 | 3 dmg, 1 Weak |
| 95 | Streamline | 2 | ATK | Common | 15 | 0 | 15 dmg |
| 96 | Sweeping Beam | 1 | ATK | Common | 6 | 1 | 6 to ALL, draw 1 |
| 97 | Claw | 0 | ATK | Common | 3 | 2 | 3 dmg (scaling simplified) |
| 98 | Barrage | 1 | ATK | Common | 4 | 0 | 4 dmg per orb |
| 99 | Charge Battery | 1 | SKL | Common | 7 | 1 | 7 Block + channel Lightning |
| 100 | Coolheaded | 1 | SKL | Common | 1 | 1 | Channel Frost, draw 1 |
| 101 | Leap | 1 | SKL | Common | 9 | 0 | 9 Block |
| 102 | Stack | 1 | SKL | Common | 0 | 0 | Block = discard pile size |
| 103 | Hologram | 1 | SKL | Common | 3 | 1 | 3 Block, draw 1 |
| 104 | Reboot | 1 | SKL | Common | 4 | 0 | Shuffle hand+disc, draw 4 |
| 105 | Turbo | 0 | SKL | Common | 2 | 0 | +2 Energy |
| 106 | Doom and Gloom | 2 | ATK | Uncommon | 10 | 1 | 10 dmg + channel Dark |
| 107 | Rip and Tear | 1 | ATK | Uncommon | 7 | 2 | 7 dmg × 2 |
| 108 | Sunder | 3 | ATK | Uncommon | 24 | 3 | 24 dmg, kill: +3 Energy |
| 109 | Blizzard | 1 | ATK | Uncommon | 2 | 0 | 2 dmg per orb channeled |
| 110 | Melter | 1 | ATK | Uncommon | 10 | 0 | Remove enemy block, 10 dmg |
| 111 | Glacier | 2 | SKL | Uncommon | 7 | 2 | 7 Block + 2 Frost orbs |
| 112 | Consume | 2 | SKL | Uncommon | 2 | 1 | +2 Focus, -1 orb slot |
| 113 | Chaos | 1 | SKL | Uncommon | 1 | 0 | Channel 1 random orb |
| 114 | Seek | 0 | SKL | Uncommon | 1 | 0 | Draw 1 |
| 115 | White Noise | 1 | SKL | Uncommon | 0 | 0 | (Simplified: no-op) |
| 116 | Skim | 1 | SKL | Uncommon | 3 | 0 | Draw 3 |
| 117 | Defragment | 1 | PWR | Uncommon | 1 | 0 | +1 Focus |
| 118 | Capacitor | 1 | PWR | Uncommon | 2 | 0 | +2 orb slots |
| 119 | Loop | 1 | PWR | Uncommon | 1 | 0 | Front orb triggers +1 |
| 120 | Heatsinks | 1 | PWR | Uncommon | 1 | 0 | Draw 1 (simplified) |
| 121 | Storm | 1 | PWR | Uncommon | 1 | 0 | Channel Lightning (simplified) |
| 122 | Static Discharge | 1 | PWR | Uncommon | 1 | 0 | Channel Lightning (simplified) |
| 123 | Electrodynamics | 2 | PWR | Rare | 2 | 0 | 2 Lightning + Lightning hits ALL |
| 124 | Thunder Strike | 3 | ATK | Rare | 7 | 0 | 7 dmg per Lightning channeled |
| 125 | Hyperbeam | 2 | ATK | Rare | 26 | 3 | 26 dmg, lose 3 Focus |
| 126 | Meteor Strike | 5 | ATK | Rare | 24 | 3 | 24 dmg + 3 Plasma orbs |
| 127 | Creative AI | 3 | PWR | Rare | 1 | 0 | (Simplified: no-op) |
| 128 | Echo Form | 3 | PWR | Rare | 1 | 0 | (Simplified: no-op) |
| 129 | Buffer | 2 | PWR | Rare | 1 | 0 | (Simplified: no-op) |
| 130 | Machine Learning | 1 | PWR | Rare | 1 | 0 | Draw 1 extra (simplified) |

> **Note:** Cards marked "simplified" have their complex mechanics reduced to simpler effects that still work within the GBA's constraints.

---

## 15. Complete Relic List

See [Section 8](#8-relic-system) for the full table.

---

## 16. Complete Potion List

See [Section 9](#9-potion-system) for the full table.

---

## 17. File Reference

### Quick Reference: "I want to change X, which file do I edit?"

| I want to... | Edit this file |
|--------------|---------------|
| Change an Ironclad card's stats | `include/gs_cards_ironclad.h` |
| Change a Silent card's stats | `include/gs_cards_silent.h` |
| Change a Defect card's stats | `include/gs_cards_defect.h` |
| Change what an Ironclad card does | `include/gs_execute_ironclad.h` |
| Change what a Silent card does | `include/gs_execute_silent.h` |
| Change what a Defect card does | `include/gs_execute_defect.h` |
| Change orb mechanics | `include/gs_orbs.h` |
| Change a card's sprite icon/color/label | `gen_icons.py` → `CARDS` list |
| Add a new card | character's `gs_cards_*.h` + `gs_execute_*.h` + `gen_icons.py` + `gs_card_sprites.h` |
| Change character starting HP/deck | `include/gs_player.h` → `init_starter_deck()` |
| Change enemy HP/damage/AI | `include/gs_enemy.h` |
| Change relic effects | `include/gs_combat_state.h` → `apply_relics()` |
| Add a new relic | `include/gs_relic.h` + `gs_combat_state.h` |
| Add a new potion | `include/gs_potion.h` |
| Change map generation | `include/gs_map.h` |
| Change combat UI layout | `src/gs_combat_scene.cpp` |
| Change title screen | `src/gs_title_scene.cpp` |
| Change map screen | `src/gs_map_scene.cpp` |
| Change reward screen | `src/gs_reward_scene.cpp` |
| Change rest site | `src/gs_rest_scene.cpp` |
| Change events | `src/gs_event_scene.cpp` |
| Change scene flow/routing | `src/main.cpp` |
| Change card reward rarity weights | `include/gs_game_state.h` → `roll_reward_card()` |
| Change how deck shuffling works | `include/gs_player.h` → `combat_deck` class |
| Change background images | `gen_backgrounds.py` |
| Change Makefile settings | `Makefile` |

### Constants You Might Want to Tweak

| Constant | File | Default | What It Does |
|----------|------|---------|-------------|
| `MAX_DECK_SIZE` | `gs_player.h` | 40 | Max cards in any pile |
| `MAX_HAND_SIZE` | `gs_player.h` | 7 | Max cards in hand |
| `STARTING_HAND_SIZE` | `gs_player.h` | 5 | Cards drawn per turn |
| `BASE_ENERGY` | `gs_player.h` | 3 | Energy per turn |
| `MAX_ENEMIES` | `gs_combat_state.h` | 3 | Max enemies per fight |
| `BASE_ORB_SLOTS` | `gs_player.h` | 3 | Starting orb slots (Defect) |
| `MAX_ORB_SLOTS` | `gs_player.h` | 6 | Max orb slots |
| `MAX_RELICS` | `gs_relic.h` | 10 | Max relics player can hold |
| `MAX_POTIONS` | `gs_potion.h` | 3 | Potion inventory slots |
| `MAP_ROWS` | `gs_map.h` | 15 | Number of floors |
| `MAP_COLS` | `gs_map.h` | 3 | Paths per floor |
| `CARD_COUNT` | `gs_card.h` | 131 | Total cards in database |

---

*Manual last updated: April 2025*
*GBA Spire — built with Butano engine for Game Boy Advance*
