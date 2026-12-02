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
| `GameObject` | `src/core/GameObject.*` | Name, `Transform`, owned components. |
| `SpriteRenderer` | `src/Renderer/SpriteRenderer.*` | Component with texture (optional), tint color, size and layer. Model matrix = owner `Transform` × size, so Transform scale changes the final size. |
| `Scene` | `src/core/Scene.*` | Owns GameObjects and an orthographic camera; add/remove/find, `Update(dt)`, and `Draw(renderer)` sorted by sprite layer. |

## Demo controls

WASD move the player · arrows move the camera · Space spawn a face · Backspace remove the last spawned face ·
T toggle the player's texture · L log resource reference counts · Esc quit.
