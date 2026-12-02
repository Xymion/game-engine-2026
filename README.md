# Tower Defense (GEP engine)

A single-level 2D Tower Defense game built on the course engine baseline:
C++20, SDL3, OpenGL 4.6 (GLAD), SDL_image and GLM.

The structure of the game follows the *Tower Base Defense* tutorial series (see
[References](#references-and-credits)): a `Game` class with lists of units, turrets and
projectiles, a tile `Level` with a flow field, a `Timer` helper, and `Unit`, `Turret` and
`Projectile` classes. Here those classes are components on the engine's GameObjects, drawn
with the engine's OpenGL renderer instead of SDL_Renderer.

## Game concept

Enemies come out of the purple spawner on the left and walk along the road to your base, the
blue tile on the right. Build turrets on the grass next to the road. Every enemy that reaches
the base costs lives. Survive all five waves to win. Kills give gold, and gold buys more turrets.

## Building and running

```bash
cmake -S . -B build
cmake --build build
```

Run `build/GEngine`, `build/<Config>/GEngine`, or `build\<Config>\GEngine.exe` (Visual Studio).
SDL3, SDL3_image and GLM are downloaded by CMake (FetchContent in `vendor/CMakeLists.txt`),
so network access is needed on the first configure. GLAD is in `vendor/glad`. Assets are
copied next to the executable.

## Controls

| Input | Action |
|---|---|
| `1` / `2` | Select the turret type: Gun / Cannon (the selected one is underlined) |
| Left click | Build the selected turret on the tile under the mouse |
| Right click | Remove the turret under the mouse (half of its cost is refunded) |
| `H` | Show / hide the help box |
| `R` | Restart (at any time, also after victory or defeat) |
| `Esc` | Quit |

## Gameplay

**Level.** A 20×10 tile map defined in code as text (`td/Level.cpp`): `.` is grass, `#` is
road, `S` is the spawner and `T` is the target (the base). The road and grass have different
colors. The tile under the mouse turns green when you can build there and red when you can't.
You can't build on the road, on an occupied tile, or without enough gold, and a message says why.

**Enemies.** Both types use the same `Unit` component and differ only in their data:

| Unit | Health | Speed (tiles/s) | Reward | Lives lost | Look |
|---|---|---|---|---|---|
| Soldier | 5 | 1.8 | 4 gold | 1 | red square |
| Tank | 30 | 1.0 | 12 gold | 3 | textured face (`awesomeface.png`) |

Units flash red when hit and show a health bar once damaged. Like in the tutorial, a unit
waits instead of walking into the unit in front of it.

**Turrets.** Both types use the same `Turret` component. A turret targets the closest unit in
range, turns its barrel towards it at a limited speed, and fires when it points at the target
and has reloaded. Projectiles fly in a straight line and hit the first unit they touch.

| Turret | Cost | Damage | Range (tiles) | Reload | Turn speed |
|---|---|---|---|---|---|
| Gun | 40 | 1 | 2.5 | 0.4 s | fast |
| Cannon | 90 | 5 | 4 | 1.5 s | slow |

**Waves.** Five waves, defined in `td/TowerDefenseGame.cpp` as a soldier count, a tank count
and a spawn interval. Units spawn one at a time with that interval. The next wave starts
8 seconds after the current wave has finished spawning and all of its units are gone. The top
bar shows `WAVE n/5`, the enemies left, or the countdown to the next wave.

**Economy, lives, end.** You start with 120 gold and 15 lives. Kills give gold; removing a
turret refunds half of its cost. **Defeat**: lives reach 0. **Victory**: all five waves are
cleared. Either way, `R` starts a new game.

## Implementation overview

```
src/
  core/       engine: GameObject, IComponent, Scene, ResourceManager, Time, InputManager, Transform
  Renderer/   engine: renderer_2d, shader, Texture, Camera, SpriteRenderer, BitmapFont
  game/       component-system self-check from the earlier assignment (logs only)
  td/         the game
    Timer.hpp            countdown timer (tutorial's Timer)
    Level.*              tile map, flow field, tile <-> world conversion
    Unit.*               enemy component + the two unit types
    Turret.*             turret component + the two turret types
    Projectile.*         projectile component
    TowerDefenseGame.*   the tutorial's Game: lists, rounds, input, economy, HUD
  game.cpp    window, GL context, main loop, letterboxed 1280x720 view
```

**Following the tutorial.** `TowerDefenseGame` has the same steps as the tutorial's `Game`:
process input, update, `UpdateUnits` (remove dead units), `UpdateProjectiles` (remove finished
ones), `UpdateSpawnUnitsIfRequired` (round timer and spawn timer), then draw. `Level` computes
the same flow field: a breadth-first search from the target gives every road tile its distance
to the target, and each tile points to its neighbour with the smallest distance. Because only
road tiles are searched, the flow field describes one fixed route.

**Using the baseline.**
- *Scene / GameObjects / components*: every tile, unit, turret, barrel and projectile is a
  `GameObject` in the `Scene`. A unit is `SpriteRenderer` + `Unit`; a turret is
  `SpriteRenderer` + `Turret`, plus a barrel object that rotates. The scene updates all
  components with delta time and draws all sprites sorted by layer. Objects are removed with
  `Scene::RemoveGameObject`.
- *Time*: delta time from `Time` drives movement, turning, reload, spawn and round timers.
- *Input*: `InputManager` for keys, mouse buttons and the mouse position.
- *Rendering, Transform, Camera*: sprites are drawn by `renderer_2d` through the orthographic
  camera (1280×720 world units). Game logic works in tile units (y down, like the tutorial);
  `Level::TileToWorld` converts them to the `Transform` position.
- *Textures / ResourceManager*: the Tank sprite loads `assets/awesomeface.png` through the
  `ResourceManager` (SDL_image), so all tanks share one texture.

## Implementation decisions

- **Tutorial structure, engine systems.** The tutorial owns plain objects in vectors and
  draws with SDL_Renderer. Here, `Unit`, `Turret` and `Projectile` became components so they
  are updated and drawn by the Scene. `TowerDefenseGame` still keeps lists of them, like the
  tutorial, for targeting and collisions.
- **Fixed route with a flow field.** The assignment asks for a predefined route, so the road
  is fixed in the map. The tutorial's flow field only runs over road tiles. Units walk from
  tile center to tile center, so they stay in the middle of the road.
- **Turret targets.** The tutorial keeps a `weak_ptr` to the target. Here the scene owns the
  objects, so a turret keeps a raw pointer and checks it against the game's unit list every
  frame (`IsUnitActive`) before using it.
- **Types as data.** Unit and turret types are small structs (`UnitType`, `TurretType`), so
  one component class serves both types.
- **No art assets.** Shapes are colored rectangles; the only image is the existing
  `awesomeface.png`. The tutorial's bitmaps and sounds are not used.

## Testing

The game was played on a virtual X display with real mouse and keyboard events (`xdotool`),
with screenshots taken along the way. Checked:
- building on the road (refused, with a message), not enough gold, removal refund, restart;
- a full game to victory (3 lives left);
- a game with too few turrets, to defeat.

A clean clone builds with the commands above.

## Implementation challenges

- **Units drifting to the road edge.** Moving along the flow direction of the current tile
  (as in the tutorial) made units turn as soon as they entered a corner tile, so they walked
  along the edge of the road. They now head for the center of the next tile.
- **Rotating barrel.** `SpriteRenderer` draws at its object's Transform, so the barrel is a
  separate GameObject. The turret moves and rotates it every frame. Tile space has y pointing
  down and world space has y pointing up, so the world rotation is the negative angle.
- **Removing objects during the update.** Projectiles and units are only flagged during the
  scene update. `TowerDefenseGame` removes them afterwards, and the Scene defers the actual
  destruction, so no component is destroyed while it is running.
- **Clean-clone builds** (earlier assignment): fixed backslash and wrong-case includes, and
  skipped SDL_image's optional codec submodules.

## References and credits

- *Tower Base Defense* C++/SDL2 tutorial series (Parts 1–9, source v1.9.1), playlist:
  <https://www.youtube.com/watch?v=52ddOanCO6Y&list=PL1v1Rwp_7pRzmjGqrvj7umNz84EKfKmi0>.
  This game follows its structure and its flow-field and turret-aiming approach; the code was
  rewritten for this engine. None of its images or sounds are used.
- [SDL3](https://github.com/libsdl-org/SDL) and [SDL_image](https://github.com/libsdl-org/SDL_image), zlib license.
- [GLM](https://github.com/g-truc/glm), MIT license.
- [GLAD 2](https://github.com/Dav1dde/glad) generated loader (`vendor/glad`).
- `assets/awesomeface.png` from [LearnOpenGL](https://learnopengl.com) by Joey de Vries, CC BY 4.0.
- Development assistance: Claude (Anthropic) via Claude Code, see [`llm-usage.md`](llm-usage.md).
