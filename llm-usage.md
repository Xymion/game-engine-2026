# LLM usage record

All entries below describe work done with **Claude (Anthropic) through Claude Code** in one
long session. The prompts were the assignment texts, pasted in full; they are summarized here
with their key instructions quoted.

> **Note to the author:** the *My understanding* fields must be written by you, in your own
> words, before submission. They are left as marked placeholders because only you can state
> what you understood and why you accepted the result.

---

## 1. Baseline: SpriteRenderer, ResourceManager, Scene

- **Date:** 2026-12-02
- **Model:** Claude - Claude Opus 5.5 (Claude Code)
- **Target:** Renderer2D / SpriteRenderer, ResourceManager, Scene, build configuration
- **Purpose:** Complete the three-phase assignment on top of the existing partial code
  (SpriteRenderer, ResourceManager with caching, Scene with camera, update and draw) and make
  the project build from a clean clone.
- **Prompt:** The full assignment text ("Implement a SpriteRenderer component … ResourceManager
  … Scene abstraction … The project builds successfully from a clean clone …"), plus
  "Use C++, SDL3, OpenGL, GLAD, and SDL_image … Do not replace the existing renderer …".
- **Output:**
  - Fixes so the build works on case-sensitive file systems (backslash and wrong-case includes).
  - SDL_image fetched without its optional codec submodules (one was unreachable).
  - RAII `Texture` and `shader` with validity checks.
  - `ResourceManager::Load/Get/Unload/ReleaseUnused/Clear` built on `std::shared_ptr`.
  - `renderer_2d` overload taking a tint and model matrix, with a 1×1 white texture for
    untextured sprites.
  - `SpriteRenderer` with texture, color, size and layer.
  - `Scene` with deferred add/remove and draw sorted by layer, and a demo scene.
- **Usage:** Code used directly and committed. Several existing bugs that were pointed out were
  also fixed (shader move-assignment without `return`, non-inline function in a header, input
  checks using `||`).
- **Verification:** Built from a fresh clone. Ran under a virtual X display with software OpenGL
  and checked a screenshot (textured and untextured sprites, rotation, scale, layer order,
  transparency). The log showed the face texture loaded once and shared by six sprites. The
  program exited cleanly with exit code 0.
- **My understanding:** _TODO (author): explain shared_ptr ownership in the ResourceManager, why
  GL resources must be freed before the context is destroyed, and how layer sorting works._

## 2. Component architecture (GameObject / IComponent)

- **Date:** 2026-12-02
- **Model:** Claude - Claude Opus 5.5 (Claude Code)
- **Target:** `IComponent`, `GameObject::AddComponent/GetComponent/Update`
- **Purpose:** Meet the component-API assignment requirements and demonstrate them with a test component.
- **Prompt:** The full assignment text ("Implement a GameObject abstraction and a common IComponent
  interface … `auto* component = gameObject.AddComponent<TestComponent>();` …").
- **Output:** A non-copyable `IComponent` with an explicit owner constructor, `static_assert`s in
  the templates, `TestComponent` and `HealthComponent`, and a startup self-check that logs
  PASS/FAIL for adding, retrieving, missing components (`nullptr`), multiple component types,
  update propagation and automatic destruction.
- **Usage:** Used directly.
- **Verification:** The startup log shows all 14 checks passing. A destruction check uses a
  live-instance counter, which proves the components are destroyed together with their GameObject.
- **My understanding:** _TODO (author): explain why components are owned by unique_ptr but
  returned as raw pointers, and how `dynamic_cast` identifies the type in GetComponent._

## 3. Tower Defense game (final project, first version)

- **Date:** 2026-12-02
- **Model:** Claude - Claude Opus 5.5 (Claude Code)
- **Target:** All gameplay systems in `src/td/`, baseline extensions, README
- **Purpose:** Build the complete single-level Tower Defense game on the baseline: level and route,
  3 enemy types, 3 tower types, 6 waves, economy, lives, victory and defeat, restart, and UI.
- **Prompt:** The full final-project text ("Develop a functional 2D Tower Defense game … at least two
  enemy types … at least two tower types … at least three waves … economy … user interface …").
  Two follow-up instructions from the author during development: **"do not generate art"** and
  **"make the UI less fancy"**.
- **Output:**
  - Data-driven definitions; `Level` (grid, waypoints, placement rules).
  - Components `Health`, `PathFollower`, `Enemy`, `HealthBar`, `Tower`, `Projectile`, plus
    effect components.
  - `WaveManager` with spawn and alive-count callbacks; `GameSession` as the single owner of
    gold, lives and the enemy list.
  - HUD drawn with `renderer_2d`, and a 5×7 pixel font defined in code.
  - Engine extensions: SpriteRenderer local rotation and offset, lazy `Start`, mouse position,
    uniform cache, `draw_rect`.
  - Testing helpers (autoplay, fixed time step, screenshots). These were removed again in
    entry 4.
- **Usage:**
  - The first version generated sprite PNGs and a font atlas with a Python script. Following the
    instruction "do not generate art", these were deleted before committing. All graphics are now
    tinted rectangles; the only image is the existing `awesomeface.png`.
  - Following "make the UI less fancy", the HUD was reduced to plain text and flat rectangles.
    Icons, text shadows, wave pips and the screen flash were removed.
- **Verification:**
  - Autoplay (fixed build order, fixed time step) played all waves to victory, before and after
    the difficulty was raised.
  - Real mouse and keyboard input was sent with `xdotool` on a virtual display, and screenshots
    were checked: invalid placement on the route (red tile with the reason), valid placement
    (green), "NOT ENOUGH GOLD" when building a Cannon with 60 gold, selling for the 60 % refund,
    pause, game speed, defeat screen, and restart through the button.
  - A clean clone builds.
- **My understanding:** _TODO (author): explain the GameSession / WaveManager / Enemy interaction,
  why projectiles store an enemy id instead of a pointer, why removal is deferred to the end of
  Scene::Update, and why objects are started lazily._

## 4. Rework: simpler game following the *Tower Base Defense* tutorial

- **Date:** 2026-12-02
- **Model:** Claude - Claude Opus 5.5 (Claude Code)
- **Target:** All of `src/td/` (replaces the version described in entry 3), `game.cpp`, README
- **Purpose:** Make the game simpler and base it on a tutorial the author chose.
- **Prompt:** "could you make the game simpler" (the author chose *simpler code*), then
  "could you use this as a base" with the tutorial playlist link, "follow approach and
  structure", and the tutorial's source code (`Tower_Base_Defense_Game_v1.9.1.zip`, Parts 1–9).
- **Output:**
  - Removed: wave manager, game session, HUD module, effects, third enemy and tower types,
    pause and speed, the autoplay and screenshot test hooks, and the SpriteRenderer additions
    that only the old version needed.
  - New files mirror the tutorial: `Timer`, `Level` (tile map and flow field), `Unit`,
    `Turret`, `Projectile`, and `TowerDefenseGame` (the tutorial's `Game`). The tutorial's
    classes became components on engine GameObjects, rendered with the engine's OpenGL
    renderer. The road is fixed, so the flow field gives a predefined route.
- **Usage:** Used directly. The tutorial code was read as a reference only. It was rewritten
  for SDL3, this engine and the assignment rules (fixed route, economy, waves, lives, win and
  lose). No tutorial images or sounds were copied. Difficulty was tuned in three test runs.
- **Verification:** Built and played on a virtual display with `xdotool` input and
  screenshots. Checked: road placement refused, not enough gold, removal refund, restart, a
  full game to victory, and a game lost through too few turrets.
- **My understanding:** _TODO (author): explain the flow field (breadth-first search distances
  and directions), how a turret turns and decides to fire, and why the game removes dead units
  after `Scene::Update` instead of inside the component._
