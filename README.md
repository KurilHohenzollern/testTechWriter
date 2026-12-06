[English](README.md) | [Русский](README.ru.md)

> **For Recruiters:** Not familiar with code? Check out the **[plain-language overview (ARCHITECTURE.md)](./ARCHITECTURE.md)** *(in Russian)* — a jargon-free explanation of what each file does and how everything works together.

# Guard AI System

Technical specification for the NPC guard behavior, perception, and inventory management module.

---

## 1. General Logic and State Machine

Guard behavior is built on three core states (`EGuardState`):

1. **`Patrolling`:** Upon initialization, the guard randomly selects one of the routes allowed for its archetype in `guard_presets.yaml` (`allowed_routes`, values from `EPatrolRoute`) and moves along waypoints. In this state, the guard is permitted to consume a `Donut` item to restore stamina.
2. **`Investigating`:** Activated if the guard is in the `Patrolling` state and hears an alert shout (`"Enemy!"`) or combat sounds within its hearing radius. The guard aborts its patrol and moves toward the sound source coordinates. If no enemy is detected, the unit returns to the `Patrolling` state.
3. **`Combat`:** Activated upon direct visual detection of an enemy (`OnEnemySpotted`) or upon spotting a target at the alert location.

![AI State Transition Diagram](./diagramAIpatrol.png)

> **Note:** The diagram above is a conceptual visualization of the core loop, provided by the game designer for reference. The authoritative description of state transitions is the text in this document. Where they differ, this specification takes precedence.

---

## 2. Alert and Response Mechanics

| Trigger | Activation Condition | Guard Action |
| :--- | :--- | :--- |
| **Visual Contact** | An enemy enters the field of view within `SightRadius` (1500 cm) | 1. Transition to the `Combat` state.<br>2. Trigger the `"Enemy!"` audio event (`BroadcastShout`) within `ShoutAlertRadius` (2500 cm).<br>3. Initiate combat action (`ExecuteCombatAction`). |
| **Alert or Combat Sound** | Received `"Enemy!"` event (up to 2500 cm) or gunshot sounds (up to 4000 cm) | 1. If the current state is `Patrolling`, transition to `Investigating`.<br>2. Plot a path to the sound source coordinates.<br>3. Upon visual contact with the target, transition to `Combat`. |

### Perception Radii: Default Values and Archetype Overrides

Default values are defined in `FGuardConfig`. Each guard archetype in `guard_presets.yaml` may override them; the effective value is the one from the archetype's `perception` block.

| Parameter | Default | `guard_standard_armed` | `guard_watchman_unarmed` |
| :--- | :---: | :---: | :---: |
| `SightRadius` (visual detection) | 1500 cm | 1500 cm | **1400 cm** |
| `ShoutAlertRadius` (`"Enemy!"` shout hearing range) | 2500 cm | 2500 cm | **2800 cm** |
| `CombatSoundRadius` (gunfire / combat sounds hearing range) | 4000 cm | 4000 cm | 4000 cm |

---

## 3. Inventory and Combat Behavior Matrix

Each guard carries a set of items (`EGuardItemType`). The **`Flashlight` slot is mandatory for 100% of units**; `Pistol` and `Donut` are issued optionally according to the archetype preset (`guard_presets.yaml`).

### Valid Loadout Combinations and Combat Behavior (`ExecuteCombatAction`)

| Inventory Combination | `Pistol` Present | Behavior Upon Entering `Combat` |
| :--- | :---: | :--- |
| `Flashlight` | No | **Illumination & Blinding Mode:** Turns on the flashlight, keeps the beam focused on the enemy, and relays their real-time coordinates to allied units. |
| `Flashlight` + `Donut` | No | **Illumination & Blinding Mode** (donut consumption is blocked until leaving combat). |
| `Flashlight` + `Pistol` | Yes | **Ranged Engagement:** Equips the pistol and opens fire on the target (switches to **Illumination & Blinding Mode** upon running out of ammo). |
| `Flashlight` + `Pistol` + `Donut` | Yes | **Ranged Engagement** (full gear loadout; switches to **Illumination & Blinding Mode** upon running out of ammo). |

---

## 4. Enumerations Reference (`enum`)

### `EPatrolRoute` — Patrol Routes

| Value | Code | Description |
| :--- | :---: | :--- |
| `None` | `0` | No route assigned (unit remains stationary) |
| `PerimeterWall` | `1` | Patrol along the outer perimeter of the location |
| `MainGate` | `2` | Guarding the main checkpoint |
| `WarehouseZone` | `3` | Sweeping the warehouse facilities |
| `AdminBuilding` | `4` | Patrolling inside the administrative building |

### `ECombatAction` — Combat Actions

| Value | Code | Description |
| :--- | :---: | :--- |
| `None` | `0` | Out of combat (no active combat action) |
| `PistolAttack` | `1` | Firing the pistol at the target (requires `Pistol` and available ammo in inventory) |
| `FlashlightBlind` | `2` | Blinding the target with the flashlight and relaying coordinates to allies (used when no pistol is present or ammo is depleted) |

---

## 5. Network State Synchronization Format (JSON)

When a guard's state changes, the game server sends an update packet to clients:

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
      "ammo": 0,
      "is_equipped": true
    },
    {
      "item_type": "Donut",
      "quantity": 1,
      "ammo": 0,
      "is_equipped": false
    }
  ]
}
```

### JSON Field Descriptions
* **`target_enemy_id`** (`integer | null`): ID of the detected player. Returns `null` if the guard is in the `Patrolling` or `Investigating` state.
* **`active_action`** (`string`): Current combat action. Takes the value `None` outside of combat (in `Patrolling` and `Investigating` states), or `PistolAttack` / `FlashlightBlind` in the `Combat` state.
* **`inventory[].ammo`** (`integer`): Current remaining ammo count (always `0` for items without ammunition, such as `Flashlight` or `Donut`).
