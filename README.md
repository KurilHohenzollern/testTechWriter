[English](README.md) | [Русский](README.ru.md)

# Guard AI System

Technical specification for the NPC guard behavior, perception, and inventory management module.

---

## 1. General Logic and State Machine

Guard behavior is driven by three core states (`EGuardState`):

1. **`Patrolling`:** Upon initialization, the guard randomly selects one of the available routes from the `EPatrolRoute` enumeration and moves between waypoints. Using the `Donut` item to restore stamina is permitted in this state.
2. **`Investigating`:** Triggered when a guard in the `Patrolling` state hears an alert shout (`"Enemy!"`) or combat sounds within their hearing radius. The guard aborts the patrol and moves toward the sound source coordinates.
3. **`Combat`:** Triggered upon direct visual detection of an enemy (`OnEnemySpotted`) or upon spotting a target at the alert location.

![AI State Machine Diagram](./diagramAIpatrol.png)

> **Note:** The diagram above is a conceptual visualization of the core loop, provided by the game designer for reference. The authoritative description of state transitions is the text in this document. Where they differ, this specification takes precedence.
---

## 2. Alert and Response Mechanics

| Trigger | Activation Condition | Guard Action |
| :--- | :--- | :--- |
| **Visual Contact** | An enemy enters the field of view within `SightRadius` (1500 cm) | 1. Transitions to the `Combat` state.<br>2. Broadcasts an `"Enemy!"` sound event (`BroadcastShout`) within `ShoutAlertRadius` (2500 cm).<br>3. Executes a combat action (`ExecuteCombatAction`). |
| **Alert or Combat Sound** | Receives an `"Enemy!"` shout event (up to 2500 cm) or gunshot sounds (up to 4000 cm) | 1. If currently `Patrolling`, transitions to `Investigating`.<br>2. Plots a path to the sound source coordinates.<br>3. Transitions to `Combat` upon establishing visual contact with the target. |

### Perception Radius: Defaults and Per-Archetype Overrides

Default values are defined in `FGuardConfig`. Each guard archetype in `guard_presets.yaml` may override them via its `perception` block.

| Parameter | Default | `guard_standard_armed` | `guard_watchman_unarmed` |
| :--- | :---: | :---: | :---: |
| `SightRadius` (visual detection) | 1500 cm | 1500 cm | **1400 cm** |
| `ShoutAlertRadius` (hearing for "Enemy!" shouts) | 2500 cm | 2500 cm | **2800 cm** |
| `CombatSoundRadius` (hearing for gunshots/combat) | 4000 cm | 4000 cm | 4000 cm |

---

## 3. Inventory and Combat Behavior Matrix

Each guard carries a set of items (`EGuardItemType`). The **`Flashlight` slot is mandatory for 100% of units**; `Pistol` and `Donut` are assigned optionally based on the preset (`guard_presets.yaml`).

### Valid Loadout Combinations and Combat Behavior (`ExecuteCombatAction`)

| Inventory Loadout | Has `Pistol` | Behavior Upon Entering `Combat` |
| :--- | :---: | :--- |
| `Flashlight` | No | **Illumination & Blinding Mode:** Turns on the flashlight, keeps the beam focused on the enemy, and broadcasts their live coordinates to allied units. |
| `Flashlight` + `Donut` | No | **Illumination & Blinding Mode** (donut consumption is locked until exiting combat). |
| `Flashlight` + `Pistol` | Yes | **Ranged Engagement:** Equips the pistol and opens fire on the target. |
| `Flashlight` + `Pistol` + `Donut` | Yes | **Ranged Engagement** (full gear loadout). |

---

## 4. Enumeration Reference (`enum`)

### `EPatrolRoute` — Patrol Routes

| Value | Code | Description |
| :--- | :---: | :--- |
| `None` | `0` | No route assigned (unit remains stationary) |
| `PerimeterWall` | `1` | Patrol along the outer facility perimeter |
| `MainGate` | `2` | Guard duty at the main checkpoint |
| `WarehouseZone` | `3` | Patrol through the warehouse area |
| `AdminBuilding` | `4` | Patrol inside the administrative building |

### `ECombatAction` — Combat Actions

| Value | Code | Description |
| :--- | :--- | :--- |
| `None` | `0` | Out of combat (no active combat action) |
| `PistolAttack` | `1` | Fires pistol at the target (requires `Pistol` in inventory) |
| `FlashlightBlind` | `2` | Blinds target with flashlight and broadcasts coordinates (used when no pistol is equipped) |

---

## 5. Network State Synchronization Format (JSON)

Whenever a guard's state changes, the game server sends an update packet to clients:

```json
{
  "guard_id": 1042,
  "state": "Combat",
  "assigned_route": "MainGate",
  "target_enemy_id": 88412,
  "active_action": "FlashlightBlind",
  "inventory": [
    {
      "item_type": "Flashlight",
      "quantity": 1,
      "is_equipped": true
    },
    {
      "item_type": "Donut",
      "quantity": 1,
      "is_equipped": false
    }
  ]
}
```

### JSON Field Descriptions
* **`target_enemy_id`** (`integer | null`): Unique identifier of the detected player. Returns `null` when the guard is in the `Patrolling` state.
* **`active_action`** (`string`): Current combat action. Accepts `PistolAttack` (if `Pistol` is present in the inventory) or `FlashlightBlind` (if no pistol is equipped).
