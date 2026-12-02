#pragma once
#include <memory>
#include <vector>
#include <glad/gl.h>
#include "SDL3/SDL.h"

class Scene;
class GameObject;
namespace gep::renderer { class renderer_2d; }

class Game
{
public:
	Game();
	~Game();
	bool init();
	void run();
	void shutdown();

private:
	bool isRunning = true;
	SDL_Window* window = nullptr;
	SDL_GLContextState* glContext = nullptr;

	std::unique_ptr<gep::renderer::renderer_2d> renderer;
	std::unique_ptr<Scene> scene;
	std::vector<GameObject*> spawned;
	int spawnCounter = 0;

	void buildDemoScene();
	void handleDemoInput(float deltaTime);
	void spawnFace();
	void onResize(int width, int height);
};
