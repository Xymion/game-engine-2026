# Tower Defense (GEP engine)

A single-level 2D Tower Defense game built on the course engine baseline:
C++20, SDL3, OpenGL 4.6 (GLAD), SDL_image and GLM.

## Game concept

Enemies enter the map through a portal on the left and walk along a fixed road to your
castle. Build towers on the grass next to the road to stop them. Every enemy that reaches
the castle costs lives. Survive all six waves to win; lose all lives and the game is over.
Killing enemies earns gold, and gold buys more towers. The challenge is in choosing tower
types and positions with limited money.

## Building and running

```bash
cmake -S . -B build
cmake --build build
```

Run `build/GEngine` (single-config generators) or `build/<Config>/GEngine.exe` (Visual Studio).
SDL3, SDL3_image and GLM are downloaded automatically by CMake (`vendor/CMakeLists.txt`,
FetchContent, network access required on the first configure). GLAD is in `vendor/glad`.
Assets are copied next to the executable and located through `SDL_GetBasePath()`, so the
game can be started from any working directory.

## Controls

| Input | Action |
|---|---|
| `1` / `2` / `3` or click a button in the top bar | Select Archer / Cannon / Frost tower (again to deselect) |
| Left click on the map | Build the selected tower on the hovered tile |
| Right click | Cancel the selection, or sell the hovered tower (60 % refund) |
| Hover a tower | Shows its range and sell value |
| `Space` | Start the next wave now (skip the countdown) |
| `F` | Game speed x1 / x2 / x3 |
| `P` | Pause |
| `R` or the *Restart* button | Restart the game (at any time, also after victory/defeat) |
| `Esc` | Cancel selection; pressed again quits |

## Gameplay

### Level
A 20×10 tile map (64 px tiles). The sandy road (route) runs from the spawn portal (left) to
the castle (right, the base). Grass tiles are buildable; the road, rocks and trees are not.
When a tower is selected the hovered tile turns green (can build) or red (cannot), with the
reason shown (on the route, blocked, occupied, not enough gold) and the tower's range circle.

### Enemies
All enemies share the same components (health, path following, enemy logic). Only their data differs:

| Enemy | Health | Speed (px/s) | Reward | Lives lost | Look |
|---|---|---|---|---|---|
| Grunt | 70 | 70 | 6 | 1 | red square |
| Runner | 40 | 135 | 5 | 1 | small spinning yellow diamond |
| Brute | 320 | 42 | 20 | 3 | large purple-tinted face (textured) |

Each wave multiplies enemy health (×1.0 … ×1.9). Damaged enemies flash white, slowed enemies turn
blue, and a health bar appears above an enemy once it has been hit. Killed enemies burst into
particles and show the gold reward.

### Towers
All towers share one `Tower` component (target the enemy furthest along the road within range,
turn the barrel, fire a projectile when the cooldown allows). Only their data differs:

| Tower | Cost | Damage | Range | Reload | Special |
|---|---|---|---|---|---|
| Archer | 50 | 16 | 160 | 0.5 s | fast single-target bolts |
| Cannon | 110 | 45 | 135 | 1.6 s | splash damage (radius 65) |
| Frost | 75 | 7 | 125 | 0.9 s | splash (45) and slows to 45 % speed for 2 s |

Projectiles home in on their target; if the target dies first, they fly on to its last position.
Hits show small particles; splash hits show a shockwave.

### Waves
Six waves are defined in code (`src/td/Definitions.hpp`). Each wave is made of groups
(enemy type, count, spawn interval, delay before the group), so enemies spawn over time.
The next wave only starts after the current one has finished spawning **and** every enemy of
it was killed or reached the base. Between waves a countdown runs (15 s before the first wave,
8 s later); `Space` skips it. The top bar shows `WAVE n/6` and the wave status
(countdown, enemies still to come, enemies left).

### Economy
You start with 160 gold. Each tower type has a cost; building deducts it, and building
without enough gold is refused (the cost turns red and an error message is shown). Kills
give gold, and clearing a wave gives a bonus (20–40 gold). Selling refunds 60 %.

### Progression and end conditions
You start with 20 lives. Enemies reaching the castle remove 1 life (Brutes 3).
**Defeat**: lives reach 0. **Victory**: all six waves completed and no enemy left. Both show a
result screen with statistics and a Restart button (`R` works too).

## Implementation overview

```
src/
  core/       engine baseline: GameObject, IComponent, Scene, ResourceManager, Time, InputManager, Transform
  Renderer/   engine baseline: renderer_2d, shader, Texture, Camera, SpriteRenderer, BitmapFont (new)
  game/       component-system self-check from the earlier assignment (runs at startup, logs only)
  td/         the Tower Defense game
    Definitions.hpp      enemy / tower / wave data and game rules
    Level.*              tile grid, route waypoints, placement rules, map visuals
    Components.*         Health, PathFollower, Enemy, HealthBar, Tower, Projectile
    Effects.*            Spinner, Effect (particles / shockwaves), FloatingText
    WaveManager.*        wave state machine (countdown -> spawning -> clearing -> ...)
    GameSession.*        one play-through: Scene, gold, lives, enemy registry, building, combat
    Hud.*                user interface drawn with renderer_2d and the bitmap font
    TowerDefenseGame.*   input handling, selection, pause / speed, restart
  game.cpp    application shell: window, GL context, main loop, letterboxed viewport
```

How the game uses the baseline:

- **Window, input, time**: SDL3 window and events. `InputManager` (extended with the mouse
  position) is used for all interaction. `Time` provides delta time, which TowerDefenseGame
  scales for pause and speed and passes to the scene. Movement, spawning, cooldowns, slows and
  effects all use that delta time.
- **Game objects and components**: everything in the world is a `GameObject` in the `Scene`:
  tiles, the castle, enemies, towers, projectiles, particles and floating texts. Behaviour is
  composed from components, for example an enemy is
  `SpriteRenderer`s + `Health` + `PathFollower` + `HealthBar` + `Enemy`.
- **Scene**: `GameSession` owns the `Scene`. The scene updates all objects with delta time and
  draws all `SpriteRenderer`s sorted by layer (`td/Layers.hpp`: ground < towers < enemies <
  projectiles < effects). Objects are removed through `Scene::RemoveGameObject`, which defers
  the removal to the end of the update, so components can remove themselves or others safely.
- **Rendering**: all world graphics are `SpriteRenderer`s drawn by `renderer_2d` through the
  orthographic `Camera` (1280×720 world units). Shapes are tinted untextured quads; the HUD
  uses `renderer_2d::draw_rect` and the bitmap font.
- **Textures and resources**: the sprite shader and the 1×1 white texture come from the
  `ResourceManager`. The Brute enemy uses `assets/awesomeface.png` loaded with SDL_image
  through the ResourceManager, so all Brutes share one texture instance.

How the game systems interact:

- `WaveManager` knows nothing about visuals. It receives a *spawn* callback and an
  *active enemy count* callback from `GameSession`.
- `Enemy` registers itself with the `GameSession` when it is created and unregisters in its
  destructor, so the session always has a valid list of enemies. Towers and projectiles query
  that list. Projectiles keep the **id** of their target instead of a pointer, so a target that
  dies on the way can never leave a dangling pointer.
- Death and reaching the base are reported by `Enemy` to `GameSession` (`OnEnemyKilled`,
  `OnEnemyReachedBase`). The session is the single place that changes gold, lives and kills,
  and that removes the object. Win and loss are checked after the scene update each frame.
- `TowerDefenseGame` turns input into session calls (`BuildTower`, `SellTower`, start a wave)
  and shows the result of each action to the player. `CheckBuild` is shared by the placement
  preview and the actual build, so the preview always matches what would happen.
- Restarting creates a new `GameSession`. Destroying the old one destroys its scene and
  resets everything.

### Baseline extensions made for the game
- `SpriteRenderer`: local rotation and offset (one object can show several parts, e.g. a
  tower's rotating barrel) and visibility.
- `GameObject`/`Scene`: objects start lazily on their first update, and components added to a
  running object start immediately. Before this, an object was started when it was added to the
  scene, which is before its components were attached.
- `renderer_2d`: `draw_rect` helper and viewport rectangle; `shader`: uniform location cache.
- `InputManager`: mouse position. `BitmapFont`: 5×7 pixel font defined in code.

## Implementation decisions

- **Data-driven types instead of subclasses.** Enemy and tower types differ only in numbers
  (`EnemyDef`, `TowerDef`), so one `Enemy` and one `Tower` component cover all types. Adding a
  type means adding a table row.
- **Small, generic components.** `Health` and `PathFollower` know nothing about the game
  rules. `Enemy` connects them to the session. This keeps movement, health and rewards separate.
- **One owner of game state.** `GameSession` owns gold, lives and the enemy list, and is the
  only place where they change. This keeps the HUD, waves and end conditions consistent.
- **No art assets.** All graphics are built from tinted rectangles. The only image is the
  existing `awesomeface.png`, kept to show the texture / ResourceManager pipeline in gameplay.
  Text uses a pixel font defined in code instead of a font library.
- **Fixed logical resolution.** The camera always shows 1280×720 world units, and the window is
  letterboxed to keep 16:9. Mouse positions are converted from window to world coordinates
  with the same viewport.

## Testing aids

`game.cpp` / `TowerDefenseGame.cpp` read some optional environment variables, used to verify
the game without a person playing:
`GEP_AUTOPLAY=1` (builds a fixed set of towers and starts waves immediately),
`GEP_FIXED_DT=0.0333` (fixed time step), `GEP_MAX_FRAMES=n`, `GEP_SCREENSHOT=file.bmp`,
`GEP_MOUSE=x,y`. With autoplay and a fixed time step the level was played to victory.
Interactive behaviour (selection, invalid placement, not enough gold, selling, pause, speed,
wave start) was tested with real X11 input events (`xdotool`) on a virtual display.

## Implementation challenges

- **Objects started before their components existed.** The Scene called `Start()` when an
  object was added, which is before the components were attached, so `Start` code never ran.
  Fixed by starting objects lazily on their first update.
- **Enemies destroyed while referenced.** Towers, projectiles and splash damage refer to
  enemies that may die in the same frame. Removal is deferred to the end of the scene update,
  enemies have an `IsActive()` flag that is cleared as soon as they die, and projectiles look
  their target up by id.
- **Fast movement past waypoints.** At high game speed an enemy can move further than the
  distance to its next waypoint in one frame. `PathFollower` spends its movement over as many
  waypoints as needed, and `WaveManager` spawns in a loop, so no spawns are lost on long frames.
- **Text without a font library.** Text is drawn from a 5×7 glyph table, merging each glyph
  row into as few quads as possible.
- **Clean-clone builds.** Include paths used Windows-style backslashes and the wrong case,
  and SDL_image tried to fetch optional codec submodules from an unreachable host. Both were
  fixed (earlier assignment), so a fresh clone builds on Linux and Windows.

## References and credits

- [SDL3](https://github.com/libsdl-org/SDL) and [SDL_image](https://github.com/libsdl-org/SDL_image), zlib license.
- [GLM](https://github.com/g-truc/glm), MIT license (Happy Bunny license also offered).
- [GLAD 2](https://github.com/Dav1dde/glad) generated loader (`vendor/glad`). Generated code: public domain / CC0;
  `khrplatform.h` © The Khronos Group, MIT-style license (see file header).
- `assets/awesomeface.png`, from [LearnOpenGL](https://learnopengl.com) by Joey de Vries, CC BY 4.0.
- Pixel font, game graphics (procedural shapes), level, balancing: made for this project.
- Development assistance: Claude (Anthropic) via Claude Code, see [`llm-usage.md`](llm-usage.md).
