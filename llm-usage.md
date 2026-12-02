# LLM usage record

Tool: **Claude (Anthropic), via Claude Code**. Date: 2026-12-02. The prompts were the
assignment texts plus the follow-up instructions quoted below.

> The *My understanding* lines must be written by the author before submission.

## 1. Baseline: SpriteRenderer, ResourceManager, Scene
- **Prompt:** the assignment text.
- **Output:** SpriteRenderer, ResourceManager (shared_ptr cache), Scene (deferred add/remove,
  layer-sorted drawing), and build fixes for clean clones.
- **Verification:** built from a fresh clone; checked a screenshot and the resource log.
- **My understanding:** _TODO_

## 2. Component architecture
- **Prompt:** the assignment text.
- **Output:** `IComponent` / `GameObject` API, `TestComponent`, and a startup self-check
  (14 PASS checks).
- **Verification:** startup log.
- **My understanding:** _TODO_

## 3. Tower Defense game
- **Prompt:** the final-project text, then these follow-ups: "do not generate art", "make the
  UI less fancy", "make the game simpler", and "use this as a base / follow approach and
  structure" with the *Tower Base Defense* tutorial source (Parts 1–9).
- **Output:** a first full version, later replaced by a simpler version that follows the
  tutorial's structure (`Timer`, `Level` flow field, `Unit`, `Turret`, `Projectile`,
  `TowerDefenseGame`), built on the engine's GameObject/Scene. Also README.md.
- **Usage:** code used and committed. The tutorial was used as a reference only; none of its
  assets were copied.
- **Verification:** clean-clone build; played with scripted input (`xdotool`) and checked
  screenshots for placement rules, refunds, restart, victory and defeat.
- **My understanding:** _TODO_
