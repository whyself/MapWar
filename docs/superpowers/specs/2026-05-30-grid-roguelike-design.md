# Grid Roguelike Design

Date: 2026-05-30

## Goal

Build the first playable Qt Quick prototype of a grid-map roguelike. The player controls a square character on a large finite tile map, moves with the arrow keys, attacks enemies by pressing toward them, and gains tokens from defeated enemies. Enemies move toward the player while respecting obstacles and occupied cells, then attack when adjacent.

The first phase focuses on the core playable loop. Complex skills, enemy varieties, upgrade UI, external art assets, and polished animation are deferred, but the data model must leave room for them.

## Technology And Architecture

Use C++ with Qt Quick/QML.

The project follows an MVC-style separation:

- Model: pure C++ gameplay state and rules.
- Controller: C++ bridge between QML input/timer events and the model.
- View: QML rendering and lightweight UI only.

QML must not own gameplay rules. It displays model snapshots, forwards input, and later hosts animation and UI panels.

## Core Components

### Model

`TileMap` stores the finite grid and tile type for each coordinate:

- Green floor: passable.
- Gray stone: impassable.

`Unit` stores shared player/enemy state:

- Stable id.
- Team or unit type.
- Grid position.
- `hp`.
- `maxHp`.
- `attackPower`.
- `attackCooldownMs`.
- `moveCooldownMs`.
- Remaining movement and attack cooldown timers.
- Skill cooldown fields, initially unused.
- `lifeStealPercent`, initially `0`.

`GameWorld` owns the current simulation:

- Map dimensions.
- Tile map.
- Player unit.
- Enemy units.
- Occupancy lookup from grid cell to unit id.
- Player token count.
- Current simulation time.

`CombatSystem` handles attacks, damage, death, token rewards, and life steal.

`EnemyAiSystem` handles enemy movement and attack decisions.

### Controller

`GameController` is exposed to QML and owns the update loop. It provides:

- Direction input methods for player movement and attack.
- A fixed or semi-fixed tick method called by a Qt timer.
- Read-only properties or model snapshot methods for visible map tiles and units.
- Signals when visible state changes.
- Camera center derived from the player position.

### View

QML owns:

- Application window.
- Keyboard input forwarding.
- Map and unit drawing.
- Simple HUD for player hp, max hp, tokens, and basic attributes.
- Future animation hooks.

The first renderer may use a custom item or canvas-style approach that only draws the visible region around the camera, plus a small buffer. The entire map must not be represented as one QML item per tile.

## Map And Camera

The first default map is finite and large, such as `300x300`.

The player starts at the center of the map. The camera follows the player so the player remains near the center of the viewport. Phase one may use immediate camera following; later animation can smooth camera movement.

Initial map generation:

- Randomly mark a small percentage of cells as stones, such as 15%.
- Keep a safe passable area around the player spawn.
- Spawn enemies on passable cells away from the player.

Generation must keep the rules simple in phase one. Guaranteeing full-map connectivity is optional for the first prototype, but the player spawn area must always be usable.

## Player Rules

Initial player attributes:

- `maxHp`: `100`.
- `hp`: `100`.
- `attackPower`: `10`.
- `attackCooldownMs`: `600`.
- `moveCooldownMs`: `400`.
- `lifeStealPercent`: `0`.
- `tokens`: `0`.

When the player presses a direction:

- If the target cell contains an enemy and attack cooldown is ready, attack that enemy and reset attack cooldown.
- If the target cell is passable, empty, and movement cooldown is ready, move into it and reset movement cooldown.
- If the target cell is stone, out of bounds, occupied by a non-target unit, or the relevant cooldown is not ready, the action fails and does not reset the cooldown.

Life steal is based on actual damage dealt:

- `healing = damageDealt * lifeStealPercent`.
- Healing cannot raise `hp` above `maxHp`.
- Life steal starts at `0`, but it is part of the upgradeable attribute model.

## Enemy Rules

Initial basic enemy attributes:

- `maxHp`: `20`.
- `hp`: `20`.
- `attackPower`: `3`.
- `attackCooldownMs`: `900`.
- `moveCooldownMs`: `500`.
- `lifeStealPercent`: `0`.

Each enemy updates from its own cooldown timers.

Movement:

- If not adjacent to the player and movement cooldown is ready, the enemy tries to hop one cell.
- Candidate directions are ranked by whether they reduce Manhattan distance to the player.
- A small random disturbance may reorder similar candidates so enemies do not move in perfect lines.
- The selected cell must be in bounds, passable, and unoccupied.
- If the chosen hop target is blocked or occupied, the enemy skips this movement attempt and waits for the next movement cooldown.

Adjacent combat:

- If an enemy is orthogonally adjacent to the player, it does not move.
- When its attack cooldown is ready, it enters a short wind-up, such as `250ms`.
- At wind-up completion, if the player is still adjacent, the enemy deals damage and resets attack cooldown.
- If the player is no longer adjacent, the attack misses or is canceled, then the enemy returns to normal decision making.

## Progression Data

Phase one includes token rewards and upgrade-ready attributes, but not a full upgrade UI.

Defeating an enemy grants tokens to the player. Upgradeable fields should be stored as normal model data rather than hardcoded constants:

- Max health.
- Attack power.
- Attack cooldown.
- Movement cooldown.
- Life steal percentage.
- Skill cooldown values.

Future upgrades may reduce cooldowns, but each cooldown should eventually have a minimum allowed value to prevent broken behavior.

Enemy scaling over time is deferred. The model may include a placeholder for elapsed-time difficulty scaling, but it should not affect phase-one balancing unless explicitly enabled later.

## Rendering Style

Phase one uses a clean abstract square style:

- Floor tiles: green.
- Stone tiles: gray.
- Player: bright blue or another clear player color.
- Enemies: red.
- Damage feedback: short flash or tint.
- Movement feedback: later hop animation hook.

External art assets are deferred. The renderer should be structured so tile and unit drawing can later switch from colored rectangles to textures or sprites.

## Testing Strategy

Core gameplay should be testable in C++ without launching the QML UI.

Initial tests should cover:

- The player cannot move into stone.
- The player attacks instead of moving when the target direction contains an enemy.
- Player attack cooldown prevents repeated immediate attacks.
- Player movement cooldown prevents repeated immediate movement.
- Life steal heals from actual damage dealt and clamps to `maxHp`.
- Enemies do not move through stone.
- Enemies skip movement when their selected target cell is occupied.
- Enemies stop moving while adjacent to the player.
- Enemy wind-up attack damages the player only if still adjacent at completion.
- Dead enemies are removed from occupancy and grant tokens.

QML verification can start as manual smoke testing: launch the app, confirm input works, camera follows the player, enemies approach, and basic HUD values update.

## Phase-One Acceptance Criteria

The first phase is complete when:

- The project builds as a Qt C++/QML application.
- A large finite green/gray grid map is visible.
- The player starts near the center and the camera follows movement.
- Arrow-key movement obeys movement cooldown and collision rules.
- Directional attacks obey attack cooldown and damage enemies.
- Enemies approach with local greedy movement plus randomness.
- Enemies cannot pass through stones or occupied cells.
- Adjacent enemies attack after wind-up and cooldown.
- Enemy deaths grant player tokens.
- Player state includes `hp`, `maxHp`, `lifeStealPercent`, attack attributes, movement attributes, and skill cooldown placeholders.
- Core model tests pass.
