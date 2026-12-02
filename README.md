# GEP engine

C++20 / SDL3 / OpenGL (GLAD) / SDL_image 2D engine.

## Build

```bash
cmake -S . -B build
cmake --build build
```

SDL3, SDL3_image and GLM are fetched automatically by CMake (`vendor/CMakeLists.txt`);
GLAD is in `vendor/glad`. The assets are copied next to the executable
(`build/<Config>/assets`) and are found through `SDL_GetBasePath()`.

## Structure

| Piece | File | Responsibility |
|---|---|---|
| `renderer_2d` | `src/Renderer/Renderer_2d.*` | Draws textured/tinted quads with an orthographic `Camera`. Untextured quads use a 1x1 white texture, so the shader has no branching (`texel * tint`). |
| `Texture`, `shader` | `src/Renderer/Texture.*`, `Shader.*` | RAII owners of GL texture / program objects (move-only, freed in the destructor). |
| `ResourceManager` | `src/core/ResourceManager.hpp` | Loads textures (id = path) and shaders (id = name) once, caches them, reports failures and hands out `std::shared_ptr`s, so resources stay valid while anything uses them. |
| `IComponent` | `src/core/Component.hpp` | Base class of all components: virtual default destructor, constructor taking the owning `GameObject*` (non-owning), `GetOwner()`, virtual `Update(float deltaTime)`. |
| `GameObject` | `src/core/GameObject.*` | Name, `Transform`, components owned by `std::unique_ptr`. `AddComponent<T>(args...)` constructs `T(this, args...)` and returns a raw non-owning pointer; `GetComponent<T>()` finds a component by type (`dynamic_cast`) or returns `nullptr`; `Update(dt)` updates all components. Components are destroyed with their GameObject. |
| `SpriteRenderer` | `src/Renderer/SpriteRenderer.*` | Component with texture (optional), tint color, size and layer. Model matrix = owner `Transform` × size, so Transform scale changes the final size. |
| `Scene` | `src/core/Scene.*` | Owns GameObjects and an orthographic camera; add/remove/find, `Update(dt)`, and `Draw(renderer)` sorted by sprite layer. |

## Component system demo

`src/game/TestComponent.hpp` contains `TestComponent` (counts updates / accumulated delta time and
live instances) and `HealthComponent`. `src/game/ComponentDemo.cpp` runs at startup and logs a PASS/FAIL
line for each check: adding, retrieving, missing component -> `nullptr`, several component types on one
object, `Update` propagation, and automatic destruction when the GameObject goes out of scope:

```cpp
GameObject gameObject("ComponentDemoObject");
auto* component = gameObject.AddComponent<TestComponent>();
auto* retrieved = gameObject.GetComponent<TestComponent>();
gameObject.Update(deltaTime);
```

The scene's `Player` object also carries a `TestComponent`, updated every frame through the Scene.

## Demo controls

WASD move the player · arrows move the camera · Space spawn a face · Backspace remove the last spawned face ·
T toggle the player's texture · L log resource reference counts · Esc quit.
