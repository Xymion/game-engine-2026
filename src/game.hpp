#pragma once
#include <memory>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include "SDL3/SDL.h"

namespace gep::renderer { class renderer_2d; }
namespace td { class TowerDefenseGame; }

// Application shell: window, OpenGL context, main loop and frame timing.
// The gameplay itself lives in td::TowerDefenseGame.
class Game
{
public:
	Game();
	~Game();
	bool init();
	void run();
	void shutdown();

	// Logical resolution of the game (world units visible on screen).
	static constexpr float LogicalWidth = 1280.f;
	static constexpr float LogicalHeight = 720.f;

private:
	bool isRunning = true;
	SDL_Window* window = nullptr;
	SDL_GLContextState* glContext = nullptr;

	std::unique_ptr<gep::renderer::renderer_2d> renderer;
	std::unique_ptr<td::TowerDefenseGame> game;

	// Letterboxed viewport in window pixels (keeps the 16:9 aspect ratio).
	glm::ivec4 viewport{ 0, 0, 1280, 720 };

	void onResize(int pixelWidth, int pixelHeight);
	glm::vec2 windowToWorld(glm::vec2 windowPosition) const;
	void saveScreenshot(const char* path) const;
};
